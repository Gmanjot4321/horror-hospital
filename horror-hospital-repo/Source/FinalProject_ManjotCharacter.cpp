#include "FinalProject_ManjotCharacter.h"
#include "FinalProject_Manjot.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "Blueprint/UserWidget.h"

#include "EscapeSaveGame.h"
#include "HealthComponent.h"
#include "HunterZombie.h"
#include "LanternBarWidget.h"
#include "Relic.h"
#include "SubtitleWidget.h"
#include "ZombieChaser.h"


AFinalProject_ManjotCharacter::AFinalProject_ManjotCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// The camera turns with the mouse, the body turns to face where it walks
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 500.f, 0.f);
	MoveComp->JumpZVelocity = 500.f;
	MoveComp->AirControl = 0.35f;
	MoveComp->MaxWalkSpeed = 500.f;
	MoveComp->MinAnalogWalkSpeed = 20.f;
	MoveComp->BrakingDecelerationWalking = 2000.f;
	MoveComp->BrakingDecelerationFalling = 1500.f;

	// Third-person camera
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

	// Lantern in the left hand. Its own body casts no shadow, or it would block its light.
	LanternMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LanternMesh"));
	LanternMesh->SetupAttachment(GetMesh(), TEXT("hand_l"));
	LanternMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LanternMesh->SetCastShadow(false);

	LanternGlassMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LanternGlassMesh"));
	LanternGlassMesh->SetupAttachment(LanternMesh);
	LanternGlassMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LanternGlassMesh->SetCastShadow(false);

	LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(LanternMesh);
	LanternLight->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
	LanternLight->SetLightColor(FLinearColor(1.f, 0.65f, 0.3f));
	LanternLight->SetAttenuationRadius(1200.f);
	LanternLight->SetCastShadows(true);

	// Subtitle text for each voice line (editable in Class Defaults)
	Subtitles.Add("Intro",          FText::FromString(TEXT("Finally, time to go home. It's been a long day. And the power's still out. Great.")));
	Subtitles.Add("PanelEmpty",     FText::FromString(TEXT("Locked. The door needs power. The panel's empty. Someone took the fuses.")));
	Subtitles.Add("RoarFirst",      FText::FromString(TEXT("What? What was that? Whatever that is, it can hear me. I shouldn't run.")));
	Subtitles.Add("MannequinFirst", FText::FromString(TEXT("Did that thing just move? It stops when the light is on it.")));
	Subtitles.Add("FuseFirst",      FText::FromString(TEXT("A fuse. That should keep the light going.")));
	Subtitles.Add("FuseLast",       FText::FromString(TEXT("That's the last one. Now it's time to get out of here.")));
	Subtitles.Add("LanternLow",     FText::FromString(TEXT("Come on. Don't go out on me.")));
	Subtitles.Add("ExitLocked",     FText::FromString(TEXT("It won't open. I need all three fuses.")));
	Subtitles.Add("PowerOn",        FText::FromString(TEXT("Come on, come on. Yes!")));
}

void AFinalProject_ManjotCharacter::BeginPlay()
{
	Super::BeginPlay();

	LoadProgress();

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	CurrentFuel = FMath::Min(StartingFuel, MaxFuel);

	// Count the fuses, then hide them until the hunt starts
	TArray<AActor*> FoundRelics;
	UGameplayStatics::GetAllActorsOfClass(this, ARelic::StaticClass(), FoundRelics);
	TotalRelics = FoundRelics.Num();
	for (AActor* Relic : FoundRelics)
	{
		Relic->SetActorHiddenInGame(true);
		Relic->SetActorEnableCollision(false);
	}

	if (HealthComponent)
	{
		HealthComponent->OnDied.AddDynamic(this, &AFinalProject_ManjotCharacter::HandleDeath);
	}
	OnTakeAnyDamage.AddDynamic(this, &AFinalProject_ManjotCharacter::OnHurt);

	// Runtime copy of the glass material so its glow can change
	if (LanternGlassMesh && LanternGlassMesh->GetMaterial(GlowMaterialIndex))
	{
		LanternMaterial = LanternGlassMesh->CreateAndSetMaterialInstanceDynamic(GlowMaterialIndex);
	}
	UpdateLantern();

	// On-screen widgets: subtitles above the HUD, lantern bar, main HUD
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (SubtitleClass)
		{
			SubtitleWidget = CreateWidget<USubtitleWidget>(PC, SubtitleClass);
			SubtitleWidget->AddToViewport(5);
			SubtitleWidget->SetVisibility(ESlateVisibility::Collapsed);
		}

		if (LanternBarClass)
		{
			if (ULanternBarWidget* Bar = CreateWidget<ULanternBarWidget>(PC, LanternBarClass))
			{
				Bar->AddToViewport();
			}
		}

		if (HUDWidgetClass)
		{
			if (UUserWidget* HUD = CreateWidget<UUserWidget>(PC, HUDWidgetClass))
			{
				HUD->AddToViewport();
			}
		}
	}

	// End of a long shift
	SayLineAfter(VO_Intro, "Intro", 1.5f);
}

void AFinalProject_ManjotCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// While dying, only glide the camera into the death view
	if (bDead)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			const FRotator Current = PC->GetControlRotation();
			PC->SetControlRotation(FMath::RInterpTo(Current, DeathViewRotation, DeltaSeconds, DeathCameraBlendSpeed));
		}

		CameraBoom->TargetArmLength = FMath::FInterpTo(
			CameraBoom->TargetArmLength, DeathCameraDistance, DeltaSeconds, DeathCameraBlendSpeed);
		return;
	}

	// The run timer only counts during the hunt, so the calm walk is not part of the best time
	if (!bGameOver && bHuntStarted)
	{
		RunTime += DeltaSeconds;
	}

	// Lift the lantern arm while the raise timer runs, lower it afterwards
	LanternRaiseTimeLeft = FMath::Max(0.f, LanternRaiseTimeLeft - DeltaSeconds);
	const float RaiseTarget = LanternRaiseTimeLeft > 0.f ? 1.f : 0.f;
	LanternRaiseAlpha = FMath::FInterpTo(LanternRaiseAlpha, RaiseTarget, DeltaSeconds, LanternRaiseBlendSpeed);

	// Sprinting makes noise the Whisper can hear
	if (bHuntStarted && bWantsToSprint && GetVelocity().SizeSquared2D() > 100.f)
	{
		SprintNoiseTimer -= DeltaSeconds;
		if (SprintNoiseTimer <= 0.f)
		{
			SprintNoiseTimer = SprintNoiseInterval;
			UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), 1.f, this, SprintNoiseRange, FName("Footstep"));
		}
	}
	else
	{
		SprintNoiseTimer = 0.f;
	}

	// The lantern only burns during the hunt
	if (bHuntStarted && bLanternOn && CurrentFuel > 0.f)
	{
		CurrentFuel = FMath::Max(0.f, CurrentFuel - FuelDrainPerSecond * DeltaSeconds);

		// Warn once with about 10 seconds left, and sputter while he says it
		if (FuelDrainPerSecond > 0.f)
		{
			const float SecondsLeft = CurrentFuel / FuelDrainPerSecond;
			if (SecondsLeft > 0.f && SecondsLeft <= 10.f && SayLine(VO_LanternLow, "LanternLow"))
			{
				StartLanternFlicker(LowFuelFlickerDuration);
			}
		}

		if (CurrentFuel <= 0.f)
		{
			bLanternOn = false;
		}

		UpdateLantern();
	}

	// After UpdateLantern, so the flicker sits on top of the normal brightness
	UpdateFlicker(DeltaSeconds);
}


// Input and movement

void AFinalProject_ManjotCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogFinalProject_Manjot, Error, TEXT("'%s' needs an Enhanced Input component."), *GetNameSafe(this));
		return;
	}

	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFinalProject_ManjotCharacter::Move);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFinalProject_ManjotCharacter::Look);
	Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AFinalProject_ManjotCharacter::Look);

	if (SprintAction)
	{
		Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AFinalProject_ManjotCharacter::StartSprint);
		Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFinalProject_ManjotCharacter::StopSprint);
	}

	if (PauseAction)
	{
		Input->BindAction(PauseAction, ETriggerEvent::Started, this, &AFinalProject_ManjotCharacter::OpenPauseMenu);
	}
}

void AFinalProject_ManjotCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void AFinalProject_ManjotCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AFinalProject_ManjotCharacter::DoMove(float Right, float Forward)
{
	if (!GetController())
	{
		return;
	}

	// Move relative to where the camera faces, ignoring its up and down tilt
	const FRotator YawRotation(0.f, GetController()->GetControlRotation().Yaw, 0.f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, Forward);
	AddMovementInput(RightDirection, Right);
}

void AFinalProject_ManjotCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController())
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AFinalProject_ManjotCharacter::DoJumpStart()
{
	Jump();
}

void AFinalProject_ManjotCharacter::DoJumpEnd()
{
	StopJumping();
}

void AFinalProject_ManjotCharacter::StartSprint()
{
	bWantsToSprint = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AFinalProject_ManjotCharacter::StopSprint()
{
	bWantsToSprint = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}


// Lantern

void AFinalProject_ManjotCharacter::UpdateLantern()
{
	// Full brightness until the last few seconds, then down to 30 percent
	const float FuelRatio = FMath::Clamp(CurrentFuel / FMath::Max(DimBelowSeconds, 1.f), 0.f, 1.f);
	const float Strength = FMath::Lerp(0.3f, 1.f, FuelRatio);

	LanternLight->SetIntensity(MaxLightIntensity * Strength);
	LanternLight->SetVisibility(bLanternOn);

	if (LanternMaterial)
	{
		LanternMaterial->SetScalarParameterValue(TEXT("GlowStrength"), bLanternOn ? MaxGlow * Strength : 0.f);
	}
}

void AFinalProject_ManjotCharacter::AddFuel(float Amount)
{
	// Once the lantern has gone out, it stays out
	if (!bLanternOn)
	{
		return;
	}

	CurrentFuel = FMath::Clamp(CurrentFuel + Amount, 0.f, MaxFuel);
	UpdateLantern();
}

float AFinalProject_ManjotCharacter::GetFuelPercent() const
{
	return MaxFuel > 0.f ? CurrentFuel / MaxFuel : 0.f;
}

int32 AFinalProject_ManjotCharacter::GetTotalChunks() const
{
	return FMath::CeilToInt(MaxFuel / FMath::Max(SecondsPerChunk, 1.f));
}

int32 AFinalProject_ManjotCharacter::GetLitChunks() const
{
	return FMath::CeilToInt(CurrentFuel / FMath::Max(SecondsPerChunk, 1.f));
}

void AFinalProject_ManjotCharacter::RaiseLantern(float Duration)
{
	LanternRaiseTimeLeft = FMath::Max(LanternRaiseTimeLeft, Duration);
}

void AFinalProject_ManjotCharacter::StartLanternFlicker(float Duration)
{
	if (!LanternLight)
	{
		return;
	}

	// Remember the normal brightness, unless a flicker is already running
	if (FlickerTimeLeft <= 0.f)
	{
		FlickerBaseIntensity = LanternLight->Intensity;
	}
	FlickerTimeLeft = Duration;
	FlickerNextChange = 0.f;
}

void AFinalProject_ManjotCharacter::UpdateFlicker(float DeltaSeconds)
{
	if (FlickerTimeLeft <= 0.f || !LanternLight)
	{
		return;
	}

	FlickerTimeLeft -= DeltaSeconds;

	// Finished, or the lantern went out: restore the brightness
	if (FlickerTimeLeft <= 0.f || !bLanternOn)
	{
		FlickerTimeLeft = 0.f;
		FlickerCurrent = 1.f;
		LanternLight->SetIntensity(FlickerBaseIntensity);
		UpdateLantern();
		return;
	}

	// Pick a new brightness every 0.04 to 0.12 seconds:
	// 1 in 4 chance of a near blackout, otherwise a small wobble
	FlickerNextChange -= DeltaSeconds;
	if (FlickerNextChange <= 0.f)
	{
		FlickerNextChange = FMath::FRandRange(0.04f, 0.12f);
		FlickerTarget = (FMath::FRand() < 0.25f)
			? FMath::FRandRange(0.03f, 0.2f)
			: FMath::FRandRange(0.6f, 1.f);
	}

	// Ease quickly toward the target so it looks like a flame, not a switch
	FlickerCurrent = FMath::FInterpTo(FlickerCurrent, FlickerTarget, DeltaSeconds, 30.f);
	LanternLight->SetIntensity(FlickerBaseIntensity * FlickerCurrent);
}


// Story flow: calm walk, panel reveal, hunt, escape

void AFinalProject_ManjotCharacter::TryExit()
{
	if (bGameOver)
	{
		return;
	}

	// First visit: the panel is empty, which starts the hunt
	if (!bHuntTriggered)
	{
		BeginHuntSequence();
		return;
	}

	// The panel reveal is still playing
	if (!bHuntStarted)
	{
		return;
	}

	// Not enough fuses yet
	if (RelicsCollected < TotalRelics)
	{
		OnExitLocked();
		return;
	}

	// All fuses: the power comes back and he escapes
	bGameOver = true;
	SetCanBeDamaged(false);

	TotalWins++;
	if (BestTime <= 0.f || RunTime < BestTime)
	{
		BestTime = RunTime;
		bNewBestTime = true;
	}
	SaveProgress();

	if (PowerOnSound)
	{
		UGameplayStatics::PlaySound2D(this, PowerOnSound);
	}

	// Cut off any line in progress so the last line always plays
	if (CurrentVoice.IsValid())
	{
		CurrentVoice->Stop();
	}

	float Wait = 1.f;
	if (SayLine(VO_PowerOn, "PowerOn"))
	{
		Wait = VO_PowerOn->GetDuration() + 0.8f;
	}

	GetWorldTimerManager().SetTimer(WinMenuTimer, [this]() { ShowMenu(WinMenuClass); }, Wait, false);
}

void AFinalProject_ManjotCharacter::BeginHuntSequence()
{
	bHuntTriggered = true;

	// Start the door cooldown now, so stepping back in doesn't rattle it straight away
	LastExitLockedTime = GetWorld()->GetTimeSeconds();

	if (ExitLockedSound)
	{
		UGameplayStatics::PlaySound2D(this, ExitLockedSound);
	}

	// Cut the intro if it is still playing, so this line is never skipped
	if (CurrentVoice.IsValid())
	{
		CurrentVoice->Stop();
	}
	SayLineAfter(VO_PanelEmpty, "PanelEmpty", 0.7f);

	// The hunt starts as he finishes the line
	const float LineLength = VO_PanelEmpty ? VO_PanelEmpty->GetDuration() : 0.f;
	GetWorldTimerManager().SetTimer(HuntTimer, this, &AFinalProject_ManjotCharacter::StartHunt,
		0.7f + LineLength + 0.2f, false);
}

void AFinalProject_ManjotCharacter::StartHunt()
{
	bHuntStarted = true;

	if (HuntStingSound)
	{
		UGameplayStatics::PlaySound2D(this, HuntStingSound);
	}

	TArray<AActor*> Found;

	// The fuses appear
	UGameplayStatics::GetAllActorsOfClass(this, ARelic::StaticClass(), Found);
	for (AActor* Relic : Found)
	{
		Relic->SetActorHiddenInGame(false);
		Relic->SetActorEnableCollision(true);
	}

	// The monsters wake up
	UGameplayStatics::GetAllActorsOfClass(this, AZombieChaser::StaticClass(), Found);
	for (AActor* Actor : Found)
	{
		Cast<AZombieChaser>(Actor)->WakeUp();
	}

	UGameplayStatics::GetAllActorsOfClass(this, AHunterZombie::StaticClass(), Found);
	for (AActor* Actor : Found)
	{
		Cast<AHunterZombie>(Actor)->WakeUp();
	}

	// Level pieces tagged "Hunt" switch on: sounds fade in
	UGameplayStatics::GetAllActorsWithTag(this, FName("Hunt"), Found);
	for (AActor* Actor : Found)
	{
		TInlineComponentArray<UActorComponent*> Components;
		Actor->GetComponents(Components);
		for (UActorComponent* Component : Components)
		{
			if (UAudioComponent* Audio = Cast<UAudioComponent>(Component))
			{
				Audio->FadeIn(2.f);
			}
			else
			{
				Component->Activate(true);
			}
		}
	}

	// Level sounds tagged "Calm" fade out
	UGameplayStatics::GetAllActorsWithTag(this, FName("Calm"), Found);
	for (AActor* Actor : Found)
	{
		TInlineComponentArray<UAudioComponent*> Sounds;
		Actor->GetComponents(Sounds);
		for (UAudioComponent* Audio : Sounds)
		{
			Audio->FadeOut(2.f, 0.f);
		}
	}
}

void AFinalProject_ManjotCharacter::OnRelicCollected(const FText& RelicName)
{
	RelicsCollected++;

	// The last fuse changes the objective, so it gets the heavier sound
	USoundBase* Sound = (RelicsCollected >= TotalRelics && ObjectiveSound) ? ObjectiveSound : FusePickupSound;
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}

	// The light was refilled, so the low fuel warning can play again later
	SpokenLines.Remove("LanternLow");

	if (RelicsCollected == 1 && RelicsCollected < TotalRelics)
	{
		SayLineAfter(VO_FuseFirst, "FuseFirst", 0.8f);
	}
	if (RelicsCollected >= TotalRelics)
	{
		SayLineAfter(VO_FuseLast, "FuseLast", 1.2f);
	}
}

FText AFinalProject_ManjotCharacter::GetObjectiveText() const
{
	if (!bHuntStarted)
	{
		return FText::FromString(TEXT("Head to the exit"));
	}
	if (RelicsCollected < TotalRelics)
	{
		return FText::FromString(TEXT("Find the fuses"));
	}
	return FText::FromString(TEXT("Escape the hospital"));
}


// Health and death

float AFinalProject_ManjotCharacter::GetHealthPercent() const
{
	return (HealthComponent && HealthComponent->MaxHealth > 0.f)
		? HealthComponent->GetCurrentHealth() / HealthComponent->MaxHealth
		: 0.f;
}

void AFinalProject_ManjotCharacter::OnHurt(AActor* DamagedActor, float Damage,
	const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	// The killing blow plays the death sound instead
	if (bDead || Damage <= 0.f)
	{
		return;
	}

	if (HurtSound)
	{
		UGameplayStatics::PlaySound2D(this, HurtSound);
	}
}

void AFinalProject_ManjotCharacter::HandleDeath()
{
	if (bGameOver)
	{
		return;
	}

	bGameOver = true;
	bDead = true;

	if (DeathSound)
	{
		UGameplayStatics::PlaySound2D(this, DeathSound);
	}

	// Death camera: turn around and look down at the body
	DeathViewRotation = GetActorRotation();
	DeathViewRotation.Yaw += 180.f;
	DeathViewRotation.Pitch = DeathCameraPitch;
	DeathViewRotation.Roll = 0.f;

	TotalDeaths++;
	SaveProgress();

	GetCharacterMovement()->DisableMovement();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	// Let the body fall without the capsule holding it up
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// PlayAnimMontage returns the montage length in seconds
	float Wait = 0.1f;
	if (DeathMontage)
	{
		Wait = PlayAnimMontage(DeathMontage);
		if (Wait <= 0.f)
		{
			Wait = 2.f;
		}
	}

	GetWorldTimerManager().SetTimer(DeathMenuTimer, [this]() { ShowMenu(LoseMenuClass); },
		Wait + DeathMenuExtraTime, false);
}


// Menus

void AFinalProject_ManjotCharacter::ShowMenu(TSubclassOf<UUserWidget> MenuClass)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !MenuClass)
	{
		return;
	}

	UUserWidget* Menu = CreateWidget<UUserWidget>(PC, MenuClass);
	if (!Menu)
	{
		return;
	}

	Menu->AddToViewport(100);

	// Menu music is a UI sound, so it keeps playing while the game is paused
	USoundBase* Music = (MenuClass == LoseMenuClass && LoseMusic) ? LoseMusic : MenuMusic;
	if (Music && !MenuMusicComponent)
	{
		MenuMusicComponent = UGameplayStatics::CreateSound2D(this, Music);
		if (MenuMusicComponent)
		{
			MenuMusicComponent->bIsUISound = true;
			MenuMusicComponent->Play();
		}
	}

	// Switch from game controls to mouse-driven menu controls
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Menu->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);

	UGameplayStatics::SetGamePaused(this, true);
}

void AFinalProject_ManjotCharacter::OpenPauseMenu()
{
	if (bGameOver || UGameplayStatics::IsGamePaused(this))
	{
		return;
	}

	// Ignore a stale pause press that arrives right after resuming
	if (GetWorld()->GetRealTimeSeconds() - LastResumeTime < 0.3f)
	{
		return;
	}

	ShowMenu(PauseMenuClass);
}

void AFinalProject_ManjotCharacter::StopMenuMusic()
{
	LastResumeTime = GetWorld()->GetRealTimeSeconds();

	if (MenuMusicComponent)
	{
		MenuMusicComponent->FadeOut(0.5f, 0.f);
		MenuMusicComponent = nullptr;
	}
}


// Save game

void AFinalProject_ManjotCharacter::LoadProgress()
{
	const FString Slot = UEscapeSaveGame::GetSlotName();
	if (!UGameplayStatics::DoesSaveGameExist(Slot, 0))
	{
		return;
	}

	if (UEscapeSaveGame* Save = Cast<UEscapeSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0)))
	{
		BestTime = Save->BestTime;
		TotalWins = Save->Wins;
		TotalDeaths = Save->Deaths;
	}
}

void AFinalProject_ManjotCharacter::SaveProgress()
{
	UEscapeSaveGame* Save = Cast<UEscapeSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UEscapeSaveGame::StaticClass()));
	if (!Save)
	{
		return;
	}

	Save->BestTime = BestTime;
	Save->Wins = TotalWins;
	Save->Deaths = TotalDeaths;
	UGameplayStatics::SaveGameToSlot(Save, UEscapeSaveGame::GetSlotName(), 0);
}

FText AFinalProject_ManjotCharacter::FormatTime(float Seconds)
{
	if (Seconds <= 0.f)
	{
		return FText::FromString(TEXT("--:--"));
	}

	const int32 Total = FMath::FloorToInt(Seconds);
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60));
}


// Voice lines

bool AFinalProject_ManjotCharacter::SayLine(USoundBase* Line, FName LineId, bool bOnlyOnce)
{
	if (!Line || bDead)
	{
		return false;
	}
	if (bOnlyOnce && SpokenLines.Contains(LineId))
	{
		return false;
	}
	// Never talk over himself
	if (CurrentVoice.IsValid() && CurrentVoice->IsPlaying())
	{
		return false;
	}

	CurrentVoice = UGameplayStatics::SpawnSound2D(this, Line, VoiceVolume);

	// Show the matching subtitle for as long as the line lasts
	if (SubtitleWidget)
	{
		if (const FText* Text = Subtitles.Find(LineId))
		{
			SubtitleWidget->ShowLine(*Text, Line->GetDuration() + 0.3f);
		}
	}

	SpokenLines.Add(LineId);
	return true;
}

void AFinalProject_ManjotCharacter::SayLineAfter(USoundBase* Line, FName LineId, float Delay, bool bOnlyOnce)
{
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, [this, Line, LineId, bOnlyOnce]()
	{
		SayLine(Line, LineId, bOnlyOnce);
	}, Delay, false);
}

void AFinalProject_ManjotCharacter::OnHeardRoar()
{
	// Waits for the roar to end before reacting
	if (!SpokenLines.Contains("RoarFirst"))
	{
		SayLineAfter(VO_RoarFirst, "RoarFirst", 2.f);
	}
}

void AFinalProject_ManjotCharacter::OnSawMannequin()
{
	if (!SpokenLines.Contains("MannequinFirst"))
	{
		SayLineAfter(VO_MannequinFirst, "MannequinFirst", 0.4f);
	}
}

void AFinalProject_ManjotCharacter::OnExitLocked()
{
	// Ignore repeat tries within 3 seconds, so walking in and out doesn't spam the rattle
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastExitLockedTime < 3.f)
	{
		return;
	}
	LastExitLockedTime = Now;

	if (ExitLockedSound)
	{
		UGameplayStatics::PlaySound2D(this, ExitLockedSound);
	}
	SayLineAfter(VO_ExitLocked, "ExitLocked", 0.7f, false);
}
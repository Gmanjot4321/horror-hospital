#include "ZombieChaser.h"
#include "FinalProject_ManjotCharacter.h"

#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"


AZombieChaser::AZombieChaser()
{
	PrimaryActorTick.bCanEverTick = false;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	// Turn to face the direction she walks
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);

	// Bigger than StopDistance, so she can still reach the player after she stops walking
	AttackRange = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRange"));
	AttackRange->SetupAttachment(RootComponent);
	AttackRange->InitSphereRadius(260.f);
	AttackRange->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));

	// Wooden creak that loops while she moves
	MoveAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MoveAudio"));
	MoveAudio->SetupAttachment(RootComponent);
	MoveAudio->bAutoActivate = false;
}

void AZombieChaser::BeginPlay()
{
	Super::BeginPlay();

	AttackRange->OnComponentBeginOverlap.AddDynamic(this, &AZombieChaser::OnAttackRangeBeginOverlap);
	AttackRange->OnComponentEndOverlap.AddDynamic(this, &AZombieChaser::OnAttackRangeEndOverlap);

	// The camera should never be pushed in by her body
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Hidden and switched off until the player finds the empty panel.
	// Movement is disabled too, or with no collision she would fall through the floor.
	if (bStartDormant)
	{
		bDormant = true;
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		GetCharacterMovement()->DisableMovement();
		return;
	}

	StartHunting();
}

void AZombieChaser::WakeUp()
{
	if (!bDormant)
	{
		return;
	}
	bDormant = false;

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	StartHunting();
}

void AZombieChaser::StartHunting()
{
	GetWorldTimerManager().SetTimer(ChaseTimer, this, &AZombieChaser::UpdateChase, 0.25f, true);
	GetWorldTimerManager().SetTimer(LightCheckTimer, this, &AZombieChaser::CheckLight, 0.1f, true);
	MoveAudio->Play();
}


// Chasing

void AZombieChaser::UpdateChase()
{
	if (bFrozen)
	{
		StuckTime = 0.f;
		return;
	}

	AAIController* AIC = Cast<AAIController>(GetController());
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!AIC || !Player)
	{
		return;
	}

	GetMesh()->GlobalAnimRateScale = 1.f;
	GetCharacterMovement()->MaxWalkSpeed = Player->IsLanternOn() ? ChaseSpeed : LanternOutSpeed;

	// Close enough: hold position. Re-pathing this close makes her twitch.
	const float DistToPlayer = FVector::Dist2D(GetActorLocation(), Player->GetActorLocation());
	if (DistToPlayer <= StopDistance + 40.f)
	{
		AIC->StopMovement();
		StuckTime = 0.f;
		RepathTime = 0.f;
		return;
	}

	// Stuck check: the controller thinks she is moving, but her body is not
	const bool bMoving = AIC->GetMoveStatus() == EPathFollowingStatus::Moving;
	if (bMoving && GetVelocity().SizeSquared2D() < 400.f)
	{
		StuckTime += 0.25f;
	}
	else
	{
		StuckTime = 0.f;
	}

	const bool bStuck = StuckTime >= 1.f;
	if (bStuck)
	{
		AIC->StopMovement();
		StuckTime = 0.f;
	}

	// Ask for a fresh path every two seconds, so a stale or partial path never strands her
	RepathTime += 0.25f;
	if (!bMoving || bStuck || RepathTime >= 2.f)
	{
		RepathTime = 0.f;

		FAIMoveRequest MoveReq(Player);
		MoveReq.SetUsePathfinding(true);
		MoveReq.SetAcceptanceRadius(StopDistance);
		MoveReq.SetAllowPartialPath(true);
		MoveReq.SetReachTestIncludesAgentRadius(true);

		AIC->MoveTo(MoveReq);
	}
}


// Lantern light check (line traces)

void AZombieChaser::CheckLight()
{
	// Once frozen she stays frozen over a wider cone, so the edge cannot flicker
	const float Angle = bFrozen ? LightHalfAngleDegrees + LightAngleHysteresis : LightHalfAngleDegrees;
	const bool bLit = IsLitAt(GetActorLocation(), Angle);

	if (bDebugLight && GEngine)
	{
		const AActor* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
		GEngine->AddOnScreenDebugMessage(101, 0.2f, bFrozen ? FColor::Green : FColor::Red,
			FString::Printf(TEXT("Frozen:%s  Lit:%s  Dist:%.0f  Speed:%.0f"),
				bFrozen ? TEXT("YES") : TEXT("NO"),
				bLit ? TEXT("YES") : TEXT("NO"),
				Player ? FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) : -1.f,
				GetVelocity().Size2D()));
	}

	if (bLit)
	{
		UnlitTime = 0.f;

		if (!bFrozen)
		{
			Freeze();
		}
		else if (AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
		{
			// Keep the lantern arm raised while she stays lit
			Player->RaiseLantern(0.3f);
		}
	}
	else
	{
		// Only unfreeze after a short time out of the light, so a brief gap doesn't release her
		UnlitTime += 0.1f;
		if (bFrozen && UnlitTime >= UnlitGraceTime)
		{
			Unfreeze();
		}
	}
}

bool AZombieChaser::IsLitAt(const FVector& Location, float HalfAngleDeg) const
{
	const AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player || !Player->IsLanternOn())
	{
		return false;
	}

	const UCameraComponent* Camera = Player->GetFollowCamera();
	if (!Camera)
	{
		return false;
	}

	// The lantern is in the player's hand, so the light comes from the player, not the camera
	const FVector LightOrigin = Player->GetActorLocation();
	const float Distance = FVector::Dist(LightOrigin, Location);

	// 1. Range. A LightRange of 0 means any distance.
	if (LightRange > 0.f && Distance > LightRange)
	{
		return false;
	}

	// 2. Cone, aimed where the camera looks. It widens up close, where the lantern lights a wide area.
	float EffectiveAngle = HalfAngleDeg;
	if (Distance < CloseFreezeRange)
	{
		const float T = Distance / FMath::Max(CloseFreezeRange, 1.f);
		EffectiveAngle = FMath::Lerp(CloseHalfAngleDegrees, HalfAngleDeg, T);
	}

	// Directions are compared flat on the floor, so tilting the camera never pushes her out of the light
	FVector Forward = Camera->GetForwardVector();
	Forward.Z = 0.f;
	Forward = Forward.GetSafeNormal();

	FVector ToSpot = Location - LightOrigin;
	ToSpot.Z = 0.f;
	ToSpot = ToSpot.GetSafeNormal();

	if (FVector::DotProduct(Forward, ToSpot) < FMath::Cos(FMath::DegreesToRadians(EffectiveAngle)))
	{
		return false;
	}

	// 3. Cover. Three traces from the player to her head, chest and legs; one clear line is enough,
	//    so a trolley at knee height cannot hide her. Only level geometry blocks the light,
	//    never other creatures, so the Whisper can't hide her from the lantern.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LanternLightCheck), false);
	Params.AddIgnoredActor(Player);
	Params.AddIgnoredActor(this);

	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	const FVector Start = LightOrigin + FVector(0.f, 0.f, 40.f);
	const FVector Targets[3] = {
		Location + FVector(0.f, 0.f, 80.f),
		Location,
		Location - FVector(0.f, 0.f, 60.f)
	};

	for (const FVector& Target : Targets)
	{
		FHitResult Hit;
		const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Hit, Start, Target, ObjectTypes, Params);

		if (bDebugLight)
		{
			DrawDebugLine(GetWorld(), Start, Target, bBlocked ? FColor::Red : FColor::Green, false, 0.12f, 0, 2.f);
		}

		if (!bBlocked)
		{
			return true;
		}
	}

	return false;
}


// Freeze and unfreeze

void AZombieChaser::Freeze()
{
	bFrozen = true;

	if (AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Player->RaiseLantern(0.5f);

		// The first time he catches her in the light, he reacts
		Player->OnSawMannequin();
	}

	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		AIC->StopMovement();
	}

	// Hard stop: nothing can move her until the movement mode is restored
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// Hold whatever animation frame is showing, like a mannequin
	GetMesh()->GlobalAnimRateScale = 0.f;
	MoveAudio->Stop();

	// No new swings, and a swing already underway is paused so its hit cannot land
	GetWorldTimerManager().ClearTimer(AttackTimer);
	GetWorldTimerManager().PauseTimer(HitTimer);
}

void AZombieChaser::Unfreeze()
{
	bFrozen = false;

	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetMesh()->GlobalAnimRateScale = 1.f;
	MoveAudio->Play();

	GetWorldTimerManager().UnPauseTimer(HitTimer);

	if (TargetInRange.IsValid())
	{
		GetWorldTimerManager().SetTimer(AttackTimer, this, &AZombieChaser::StartSwing,
			AttackInterval, true, AttackStartDelay);
	}

	// Ask for a path straight away instead of waiting for the next chase update
	RepathTime = 2.f;
	UpdateChase();
}


// Attack

void AZombieChaser::OnAttackRangeBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the player's body capsule counts
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor);
	if (!Player || OtherComp != Player->GetCapsuleComponent())
	{
		return;
	}

	TargetInRange = Player;

	// A frozen mannequin waits. Unfreeze starts the attacks if the player is still here.
	if (!bFrozen)
	{
		GetWorldTimerManager().SetTimer(AttackTimer, this, &AZombieChaser::StartSwing,
			AttackInterval, true, AttackStartDelay);
	}
}

void AZombieChaser::OnAttackRangeEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor);
	if (!Player || OtherComp != Player->GetCapsuleComponent())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(AttackTimer);
	TargetInRange.Reset();
}

void AZombieChaser::StartSwing()
{
	AActor* Target = TargetInRange.Get();
	if (bFrozen || !Target)
	{
		return;
	}

	GetMesh()->GlobalAnimRateScale = 1.f;

	if (AttackMontage)
	{
		PlayAnimMontage(AttackMontage);
	}

	// Damage lands a moment later, when the arm connects
	GetWorldTimerManager().SetTimer(HitTimer, this, &AZombieChaser::ApplyHit, HitDelay, false);
}

void AZombieChaser::ApplyHit()
{
	if (bFrozen)
	{
		return;
	}

	AActor* Target = TargetInRange.Get();
	if (!Target)
	{
		return;
	}

	// Once the lantern is out, one hit kills
	const AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(Target);
	const bool bLanternOut = Player && !Player->IsLanternOn();
	const float Damage = bLanternOut ? LanternOutDamage : AttackDamage;

	UGameplayStatics::ApplyDamage(Target, Damage, GetController(), this, UDamageType::StaticClass());
}
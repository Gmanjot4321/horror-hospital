#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "FinalProject_ManjotCharacter.generated.h"

class UAnimMontage;
class UAudioComponent;
class UCameraComponent;
class UHealthComponent;
class UInputAction;
class ULanternBarWidget;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;
class USpringArmComponent;
class UStaticMeshComponent;
class USubtitleWidget;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 * The player: a night-shift worker trying to leave the hospital.
 * Carries a lantern that burns down during the hunt, collects fuses.
 */
UCLASS(abstract)
class AFinalProject_ManjotCharacter : public ACharacter
{
	GENERATED_BODY()

	// Components

	/** Spring arm that keeps the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Third-person camera on the end of the boom */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Health shared with the enemies' damage system */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UHealthComponent* HealthComponent;

	/** The lantern held in the left hand. The mesh is chosen in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* LanternMesh;

	/** The lantern's glass, which glows while it burns */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* LanternGlassMesh;

	/** The lantern's light */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* LanternLight;

public:
	AFinalProject_ManjotCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Input

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	/** Hold W + Shift to run */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* SprintAction;

	/** Opens the pause menu */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* PauseAction;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Movement

	/** Default speed. Sprinting only applies while Shift is held. */
	UPROPERTY(EditAnywhere, Category = "Movement")
	float WalkSpeed = 300.f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float SprintSpeed = 600.f;

	bool bWantsToSprint = false;

	void StartSprint();
	void StopSprint();

	// Noise (heard by the Whisper)

	/** Seconds between footstep noises while sprinting */
	UPROPERTY(EditAnywhere, Category = "Noise")
	float SprintNoiseInterval = 0.4f;

	/** How far a sprinting footstep can be heard (100 units is 1 metre) */
	UPROPERTY(EditAnywhere, Category = "Noise")
	float SprintNoiseRange = 1500.f;

	float SprintNoiseTimer = 0.f;

	// Lantern

	/** Most seconds of light the lantern can hold */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float MaxFuel = 90.f;

	/** Seconds of light the lantern starts with */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float StartingFuel = 30.f;

	/** Fuel used per second during the hunt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float FuelDrainPerSecond = 1.f;

	/** Each chunk of the HUD bar stands for this many seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float SecondsPerChunk = 10.f;

	/** The light starts to dim below this many seconds of fuel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float DimBelowSeconds = 10.f;

	/** Light brightness with a full tank */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lantern")
	float MaxLightIntensity = 5000.f;

	/** Glow strength of the glass with a full tank */
	UPROPERTY(EditAnywhere, Category = "Lantern")
	float MaxGlow = 20.f;

	/** Material slot of the glass mesh that glows */
	UPROPERTY(EditAnywhere, Category = "Lantern")
	int32 GlowMaterialIndex = 0;

	/** How quickly the lantern arm lifts and lowers */
	UPROPERTY(EditAnywhere, Category = "Lantern")
	float LanternRaiseBlendSpeed = 6.f;

	/** How long the lantern sputters while the low fuel line plays */
	UPROPERTY(EditDefaultsOnly, Category = "Lantern|Flicker")
	float LowFuelFlickerDuration = 2.8f;

	/** Widget that draws the chunked fuel bar */
	UPROPERTY(EditAnywhere, Category = "Lantern")
	TSubclassOf<ULanternBarWidget> LanternBarClass;

	UPROPERTY(BlueprintReadOnly, Category = "Lantern")
	float CurrentFuel = 0.f;

	/** Becomes false when the fuel runs out, and stays false */
	UPROPERTY(BlueprintReadOnly, Category = "Lantern")
	bool bLanternOn = true;

	/** Runtime copy of the glass material, so its glow can change */
	UPROPERTY()
	UMaterialInstanceDynamic* LanternMaterial = nullptr;

	float LanternRaiseTimeLeft = 0.f;
	float LanternRaiseAlpha = 0.f;

	/** Sets brightness, glow and visibility from the fuel level */
	void UpdateLantern();

	// Objective and progress

	int32 RelicsCollected = 0;
	int32 TotalRelics = 0;
	bool bGameOver = false;

	float RunTime = 0.f;
	float BestTime = 0.f;
	int32 TotalWins = 0;
	int32 TotalDeaths = 0;
	bool bNewBestTime = false;

	void LoadProgress();
	void SaveProgress();

	// Death

	/** Played when the player dies. Leave empty to go straight to the menu. */
	UPROPERTY(EditAnywhere, Category = "Death")
	UAnimMontage* DeathMontage = nullptr;

	/** Extra seconds to hold on the body before the lose menu */
	UPROPERTY(EditAnywhere, Category = "Death")
	float DeathMenuExtraTime = 0.6f;

	/** How close the camera comes during the death animation */
	UPROPERTY(EditAnywhere, Category = "Death")
	float DeathCameraDistance = 250.f;

	/** How steeply the camera looks down at the body. Negative looks down. */
	UPROPERTY(EditAnywhere, Category = "Death")
	float DeathCameraPitch = -30.f;

	/** How quickly the camera moves into the death view */
	UPROPERTY(EditAnywhere, Category = "Death")
	float DeathCameraBlendSpeed = 3.f;

	/** True once dead. The Animation Blueprint reads it to switch off the arm IK. */
	UPROPERTY(BlueprintReadOnly, Category = "Death")
	bool bDead = false;

	FRotator DeathViewRotation;
	FTimerHandle DeathMenuTimer;

	/** Bound to the health component's OnDied */
	UFUNCTION()
	void HandleDeath();

	//  Menus and HUD

	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, Category = "Menus")
	TSubclassOf<UUserWidget> WinMenuClass;

	UPROPERTY(EditAnywhere, Category = "Menus")
	TSubclassOf<UUserWidget> LoseMenuClass;

	UPROPERTY(EditAnywhere, Category = "Menus")
	TSubclassOf<UUserWidget> PauseMenuClass;

	/** Shows a menu, switches to mouse controls and pauses the game */
	void ShowMenu(TSubclassOf<UUserWidget> MenuClass);

	void OpenPauseMenu();

	// Audio

	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* HurtSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* DeathSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* FusePickupSound = nullptr;

	/** Plays on the last fuse, when the objective changes */
	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* ObjectiveSound = nullptr;

	/** Sharp hit when the hunt starts */
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	USoundBase* HuntStingSound;

	/** Electrical hum when the fuses go into the panel */
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	USoundBase* PowerOnSound;

	/** Loops behind the pause and win menus */
	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* MenuMusic = nullptr;

	/** Plays once on the lose screen instead of MenuMusic */
	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* LoseMusic = nullptr;

	UPROPERTY()
	UAudioComponent* MenuMusicComponent = nullptr;

	/** Bound to OnTakeAnyDamage, plays the hurt sound */
	UFUNCTION()
	void OnHurt(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	// Voice lines and subtitles

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_Intro;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_PanelEmpty;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_RoarFirst;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_MannequinFirst;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_FuseFirst;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_FuseLast;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_LanternLow;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_ExitLocked;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* VO_PowerOn;

	/** Door rattle when the exit is locked */
	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	USoundBase* ExitLockedSound;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	float VoiceVolume = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	TSubclassOf<USubtitleWidget> SubtitleClass;

	/** Subtitle text for each voice line, by line ID */
	UPROPERTY(EditDefaultsOnly, Category = "Audio|Voice")
	TMap<FName, FText> Subtitles;

public:
	// Input (also usable from UI)

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	bool IsSprinting() const { return bWantsToSprint; }

	//  Lantern

	/** Adds fuel. Does nothing once the lantern has gone out. */
	UFUNCTION(BlueprintCallable, Category = "Lantern")
	void AddFuel(float Amount);

	/** 0 to 1, for the HUD */
	UFUNCTION(BlueprintPure, Category = "Lantern")
	float GetFuelPercent() const;

	/** Number of chunks in the HUD bar */
	UFUNCTION(BlueprintPure, Category = "Lantern")
	int32 GetTotalChunks() const;

	/** Number of chunks still lit */
	UFUNCTION(BlueprintPure, Category = "Lantern")
	int32 GetLitChunks() const;

	UFUNCTION(BlueprintPure, Category = "Lantern")
	bool IsLanternOn() const { return bLanternOn; }

	/** Called by the mannequin when the lantern freezes her: the arm lifts for this many seconds */
	void RaiseLantern(float Duration);

	/** Smoothed the Animation, Blueprint reads it to lift the lantern arm. */
	UFUNCTION(BlueprintPure, Category = "Lantern")
	float GetLanternRaiseAlpha() const { return LanternRaiseAlpha; }

	// Objective

	/** Called by a fuse when it is picked up */
	void OnRelicCollected(const FText& RelicName);

	/** Called by the exit zone: starts the hunt, says the door is locked, or wins */
	void TryExit();

	UFUNCTION(BlueprintPure, Category = "Objective")
	int32 GetRelicsCollected() const { return RelicsCollected; }

	UFUNCTION(BlueprintPure, Category = "Objective")
	int32 GetTotalRelics() const { return TotalRelics; }

	/** The HUD objective line, which changes with each phase */
	UFUNCTION(BlueprintPure, Category = "Objective")
	FText GetObjectiveText() const;

	/** False during the calm walk to the exit */
	UFUNCTION(BlueprintPure, Category = "Objective")
	bool IsHuntStarted() const { return bHuntStarted; }

	// Health

	/** 0 to 1, for the HUD health bar */
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	// Save data (for menus)

	UFUNCTION(BlueprintPure, Category = "Save")
	float GetRunTime() const { return RunTime; }

	UFUNCTION(BlueprintPure, Category = "Save")
	float GetBestTime() const { return BestTime; }

	UFUNCTION(BlueprintPure, Category = "Save")
	int32 GetTotalWins() const { return TotalWins; }

	UFUNCTION(BlueprintPure, Category = "Save")
	int32 GetTotalDeaths() const { return TotalDeaths; }

	/** True if this run beat the saved best time */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool IsNewBestTime() const { return bNewBestTime; }

	/** Turns seconds into text like 1:42, or --:-- when there is no time yet */
	UFUNCTION(BlueprintPure, Category = "Save")
	static FText FormatTime(float Seconds);

	// Audio and voice

	/** Called by the pause menu's Resume button */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopMenuMusic();

	/** Plays a voice line with its subtitle. Returns true if it started. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Voice")
	bool SayLine(USoundBase* Line, FName LineId, bool bOnlyOnce = true);

	/** Same as SayLine, after a delay */
	void SayLineAfter(USoundBase* Line, FName LineId, float Delay, bool bOnlyOnce = true);

	/** Reactions triggered by the enemies and the exit */
	void OnHeardRoar();
	void OnSawMannequin();

	UFUNCTION(BlueprintCallable, Category = "Audio|Voice")
	void OnExitLocked();

	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }

private:
	// Story flow

	bool bHuntTriggered = false;   // panel found, the reveal is playing
	bool bHuntStarted = false;     // monsters awake, lantern burning
	FTimerHandle HuntTimer;
	FTimerHandle WinMenuTimer;
	float LastResumeTime = -100.f; // real time when the pause menu was last closed

	void BeginHuntSequence();
	void StartHunt();

	// Voice state

	TSet<FName> SpokenLines;
	TWeakObjectPtr<UAudioComponent> CurrentVoice;
	float LastExitLockedTime = -100.f;

	UPROPERTY()
	USubtitleWidget* SubtitleWidget;

	// Lantern flicker

	float FlickerTimeLeft = 0.f;
	float FlickerBaseIntensity = 0.f;
	float FlickerNextChange = 0.f;
	float FlickerTarget = 1.f;
	float FlickerCurrent = 1.f;

	void StartLanternFlicker(float Duration);
	void UpdateFlicker(float DeltaSeconds);
};
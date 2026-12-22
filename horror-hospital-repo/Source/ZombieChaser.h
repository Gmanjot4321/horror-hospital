#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombieChaser.generated.h"

class UAnimMontage;
class UAudioComponent;
class USphereComponent;

/**
 * The mannequin. Walks toward the player, freezes in place while the lantern light
 * is on her, and attacks only when the player looks away. Once the lantern dies,
 * she runs and one hit kills.
 */
UCLASS()
class FINALPROJECT_MANJOT_API AZombieChaser : public ACharacter
{
	GENERATED_BODY()

public:
	AZombieChaser();

	/** Shows her and starts the hunt. Called by the player when the hunt starts. */
	void WakeUp();

protected:
	virtual void BeginPlay() override;

	//  Components

	/** Invisible sphere that detects the player within reach */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* AttackRange;

	/** Looping creak while she moves, silent while frozen */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	UAudioComponent* MoveAudio;

	//  Movement

	/** Hidden and switched off until the hunt starts */
	UPROPERTY(EditAnywhere, Category = "Zombie")
	bool bStartDormant = true;

	/** Speed while stalking the player with the lantern lit */
	UPROPERTY(EditAnywhere, Category = "Zombie")
	float ChaseSpeed = 250.f;

	/** Speed once the lantern is out. */
	UPROPERTY(EditAnywhere, Category = "Zombie")
	float LanternOutSpeed = 480.f;

	/** How close she comes before stopping. Must be smaller than the attack sphere radius. */
	UPROPERTY(EditAnywhere, Category = "Zombie")
	float StopDistance = 200.f;

	// Attack

	/** Damage per hit while the lantern is lit */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	float AttackDamage = 25.f;

	/** Damage per hit once the lantern is out. More than the player's health, so one hit kills. */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	float LanternOutDamage = 1000.f;

	/** Seconds between swings */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	float AttackInterval = 1.f;

	/** Delay before the first swing once she is in range and free to move */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	float AttackStartDelay = 0.15f;

	/** Seconds from the start of a swing until the hit lands. Matched the strike in the montage. */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	float HitDelay = 0.35f;

	/** Animation played at the start of a swing */
	UPROPERTY(EditAnywhere, Category = "Zombie|Attack")
	UAnimMontage* AttackMontage = nullptr;

	// Light

	/** How far the light can freeze her (100 units is 1 metre). 0 means no limit. */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float LightRange = 1500.f;

	/** Half the width of the cone the player must be looking within, in degrees */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float LightHalfAngleDegrees = 25.f;

	/** Extra degrees she stays frozen for once frozen, so the cone edge doesn't flicker */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float LightAngleHysteresis = 12.f;

	/** Below this distance the cone widens toward CloseHalfAngleDegrees */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float CloseFreezeRange = 500.f;

	/** Cone half-angle at point blank, where the lantern lights a wide area */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float CloseHalfAngleDegrees = 40.f;

	/** How long she must stay out of the light before moving again */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	float UnlitGraceTime = 0.2f;

	/** Draws the light traces and a status readout, for testing */
	UPROPERTY(EditAnywhere, Category = "Zombie|Light")
	bool bDebugLight = false;

	UFUNCTION()
	void OnAttackRangeBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnAttackRangeEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	/** Starts the chase and light check timers */
	void StartHunting();

	/** Runs four times a second: walks her toward the player, or holds her in place */
	void UpdateChase();

	/** Runs ten times a second: decides whether the lantern is on her */
	void CheckLight();

	/** True if the lantern reaches this spot: in range, inside the cone, and not behind cover */
	bool IsLitAt(const FVector& Location, float HalfAngleDeg) const;

	void Freeze();
	void Unfreeze();
	void StartSwing();
	void ApplyHit();

	bool bDormant = false;
	bool bFrozen = false;

	/** Seconds she has stood still while the controller thinks she is moving */
	float StuckTime = 0.f;

	/** Seconds since the last path request */
	float RepathTime = 0.f;

	/** Seconds she has been out of the light while frozen */
	float UnlitTime = 0.f;

	/** The player, while inside the attack sphere */
	TWeakObjectPtr<AActor> TargetInRange;

	FTimerHandle ChaseTimer;
	FTimerHandle LightCheckTimer;
	FTimerHandle AttackTimer;
	FTimerHandle HitTimer;
};
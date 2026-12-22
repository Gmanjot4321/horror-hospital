#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HunterZombie.generated.h"

class UAnimMontage;
class UAudioComponent;
class UBehaviorTree;
class USoundBase;
class USphereComponent;

/**
 * The Whisper: a blind crawler that hunts by sound.
 * Its controller hears the player sprint; the Behavior Tree then makes it roar,
 * rush to the noise, search nearby and give up. Attacks anything in claw reach.
 */
UCLASS()
class FINALPROJECT_MANJOT_API AHunterZombie : public ACharacter
{
	GENERATED_BODY()

public:
	AHunterZombie();

	/** Faces the noise, roars, and returns how many seconds the roar lasts */
	float PlayRoar(const FVector& NoiseLocation);

	/** Shows it and lets it hunt. Called by the player when the hunt starts. */
	void WakeUp();

	UBehaviorTree* GetBehaviorTree() const { return BehaviorTreeAsset; }

protected:
	virtual void BeginPlay() override;

	// Components

	/** Invisible sphere that detects the player within claw reach */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* AttackRange;

	/** Constant breathing, louder as it closes in */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	UAudioComponent* BreathAudio;

	// AI and movement

	/** The Behavior Tree this hunter runs */
	UPROPERTY(EditAnywhere, Category = "AI")
	UBehaviorTree* BehaviorTreeAsset = nullptr;

	/** Crawl speed when rushing to a noise */
	UPROPERTY(EditAnywhere, Category = "Hunter")
	float RunSpeed = 550.f;

	/** Hidden and switched off until the hunt starts */
	UPROPERTY(EditAnywhere, Category = "Hunter")
	bool bStartDormant = true;

	// Animation and audio

	UPROPERTY(EditAnywhere, Category = "Hunter|Animation")
	UAnimMontage* RoarMontage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Hunter|Animation")
	UAnimMontage* AttackMontage = nullptr;

	/** Played when it roars after hearing the player */
	UPROPERTY(EditAnywhere, Category = "Hunter|Audio")
	USoundBase* RoarSound = nullptr;

	// Attack

	UPROPERTY(EditAnywhere, Category = "Hunter|Attack")
	float AttackDamage = 25.f;

	/** Seconds between swings */
	UPROPERTY(EditAnywhere, Category = "Hunter|Attack")
	float AttackInterval = 1.4f;

	/** Seconds from the start of a swing until the first strike lands */
	UPROPERTY(EditAnywhere, Category = "Hunter|Attack")
	float HitDelay = 0.4f;

	/** Seconds until a second strike lands. 0 means the animation has only one strike. */
	UPROPERTY(EditAnywhere, Category = "Hunter|Attack")
	float SecondHitDelay = 0.f;

	UFUNCTION()
	void OnAttackRangeBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnAttackRangeEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	void StartSwing();
	void ApplyHit();

	bool bDormant = false;

	/** The player, while inside the attack sphere */
	TWeakObjectPtr<AActor> TargetInRange;

	FTimerHandle AttackTimer;
	FTimerHandle HitTimer;
	FTimerHandle SecondHitTimer;
};
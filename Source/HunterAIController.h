#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "HunterAIController.generated.h"

class UAISenseConfig_Hearing;

/**
 * The Whisper's brain. It can only hear: AI Perception picks up the player's
 * sprinting footsteps and writes them to the Blackboard, and the Behavior Tree
 * reacts (roar, investigate, search, give up).
 */
UCLASS()
class FINALPROJECT_MANJOT_API AHunterAIController : public AAIController
{
	GENERATED_BODY()

public:
	AHunterAIController();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	/** How far the Whisper can hear (100 units is 1 metre) */
	UPROPERTY(EditAnywhere, Category = "AI")
	float HearingRange = 3000.f;

	/** Runs every time the Whisper hears a noise */
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

private:
	UPROPERTY()
	UAISenseConfig_Hearing* HearingConfig;
};
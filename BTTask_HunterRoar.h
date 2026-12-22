#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_HunterRoar.generated.h"

/**
 * Behavior Tree task: the Whisper turns to the noise it heard and roars.
 * The task stays running until the roar animation has finished.
 */
UCLASS()
class FINALPROJECT_MANJOT_API UBTTask_HunterRoar : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_HunterRoar();

	/** Starts the roar and clears the HeardNoise flag */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	/** Size of the per-task memory that stores the roar's remaining time */
	virtual uint16 GetInstanceMemorySize() const override;

protected:
	/** Counts down the roar and finishes the task when it ends */
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
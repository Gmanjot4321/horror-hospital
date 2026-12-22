#include "BTTask_HunterRoar.h"
#include "HunterZombie.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

namespace
{
	// Memory kept for each running copy of this task
	struct FHunterRoarMemory
	{
		float TimeLeft;
	};
}

UBTTask_HunterRoar::UBTTask_HunterRoar()
{
	NodeName = TEXT("Hunter Roar");

	// TickTask counts down the roar while it plays
	bNotifyTick = true;
}

uint16 UBTTask_HunterRoar::GetInstanceMemorySize() const
{
	return sizeof(FHunterRoarMemory);
}

EBTNodeResult::Type UBTTask_HunterRoar::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIC = OwnerComp.GetAIOwner();
	AHunterZombie* Hunter = AIC ? Cast<AHunterZombie>(AIC->GetPawn()) : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();

	if (!Hunter || !BB)
	{
		return EBTNodeResult::Failed;
	}

	// Face the noise, roar, and store how long the roar lasts
	FHunterRoarMemory* Memory = CastInstanceNodeMemory<FHunterRoarMemory>(NodeMemory);
	Memory->TimeLeft = Hunter->PlayRoar(BB->GetValueAsVector(TEXT("NoiseLocation")));

	// This noise is handled. A new noise sets the flag again.
	BB->SetValueAsBool(TEXT("HeardNoise"), false);

	// Keep running until TickTask says the roar is over
	return EBTNodeResult::InProgress;
}

void UBTTask_HunterRoar::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FHunterRoarMemory* Memory = CastInstanceNodeMemory<FHunterRoarMemory>(NodeMemory);
	Memory->TimeLeft -= DeltaSeconds;

	if (Memory->TimeLeft <= 0.f)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}
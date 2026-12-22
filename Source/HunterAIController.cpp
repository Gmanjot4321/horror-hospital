#include "HunterAIController.h"
#include "HunterZombie.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"

AHunterAIController::AHunterAIController()
{
	SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("HunterPerception")));

	// Hearing is the Whisper's only sense. The player counts as "neutral",
	// so all three affiliations are allowed.
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = HearingRange;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	GetPerceptionComponent()->ConfigureSense(*HearingConfig);
	GetPerceptionComponent()->SetDominantSense(HearingConfig->GetSenseImplementation());
}

void AHunterAIController::BeginPlay()
{
	Super::BeginPlay();

	if (UAIPerceptionComponent* Perception = GetPerceptionComponent())
	{
		Perception->OnTargetPerceptionUpdated.AddDynamic(this, &AHunterAIController::OnTargetPerceptionUpdated);
	}
}

void AHunterAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Run the Behavior Tree chosen in the Whisper's Blueprint
	AHunterZombie* Hunter = Cast<AHunterZombie>(InPawn);
	if (Hunter && Hunter->GetBehaviorTree())
	{
		RunBehaviorTree(Hunter->GetBehaviorTree());
	}
}

void AHunterAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!BB)
	{
		return;
	}

	// Always track the latest sound, so the Whisper heads to where you are now
	BB->SetValueAsVector(TEXT("NoiseLocation"), Stimulus.StimulusLocation);

	// Only set the flag when it changes, so the tree isn't restarted on every footstep
	if (!BB->GetValueAsBool(TEXT("HeardNoise")))
	{
		BB->SetValueAsBool(TEXT("HeardNoise"), true);
	}
}
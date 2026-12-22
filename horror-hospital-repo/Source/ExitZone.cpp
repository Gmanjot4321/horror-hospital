#include "ExitZone.h"
#include "FinalProject_ManjotCharacter.h"
#include "Components/BoxComponent.h"

AExitZone::AExitZone()
{
	PrimaryActorTick.bCanEverTick = false;

	// Invisible box that notices the player walking in, but never blocks anyone
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->InitBoxExtent(FVector(150.f, 150.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
}

void AExitZone::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AExitZone::OnTriggerBeginOverlap);
}

void AExitZone::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the player can use the exit. The player decides what happens:
	// start the hunt, say the door is locked, or win.
	if (AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor))
	{
		Player->TryExit();
	}
}
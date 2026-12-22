#include "Relic.h"
#include "FinalProject_ManjotCharacter.h"
#include "PickupToastWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ARelic::ARelic()
{
	// Tick spins the mesh
	PrimaryActorTick.bCanEverTick = true;

	// Invisible sphere that notices the player walking into it
	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->InitSphereRadius(90.f);
	Trigger->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARelic::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	Mesh->SetStaticMesh(RelicMesh);
	Mesh->SetRelativeScale3D(FVector(MeshScale));
}

void ARelic::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ARelic::OnTriggerBeginOverlap);
}

void ARelic::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Slowly spin the visible mesh so it catches the eye
	Mesh->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaTime, 0.f));
}

void ARelic::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the player can pick it up, not the enemies
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor);
	if (!Player)
	{
		return;
	}

	Player->AddFuel(FuelAmount);
	Player->OnRelicCollected(RelicName);

	// Pickup note, for example "Fuse A / +30 seconds of light"
	if (ToastClass)
	{
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (UPickupToastWidget* Toast = CreateWidget<UPickupToastWidget>(PC, ToastClass))
		{
			Toast->Setup(RelicName, FText::Format(INVTEXT("+{0} seconds of light"), FMath::RoundToInt(FuelAmount)));
			Toast->AddToViewport(50);
		}
	}

	Destroy();
}
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Relic.generated.h"

class UPickupToastWidget;
class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * A fuse the player collects. (The class kept its original name, Relic.)
 * Walking into it adds lantern fuel, counts toward the objective,
 * shows a pickup note, and removes the fuse from the level.
 */
UCLASS()
class FINALPROJECT_MANJOT_API ARelic : public AActor
{
	GENERATED_BODY()

public:
	ARelic();

	virtual void Tick(float DeltaTime) override;

	/** Runs in the editor when the fuse is placed or its settings change */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Name shown to the player, like "Fuse A" */
	const FText& GetRelicName() const { return RelicName; }

protected:
	virtual void BeginPlay() override;

	// Components

	/** Invisible sphere that detects the player walking in */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* Trigger;

	/** What the fuse looks like */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* Mesh;

	// Per-fuse settings

	/** Name shown on the pickup note. Give each fuse in the level its own. */
	UPROPERTY(EditAnywhere, Category = "Relic")
	FText RelicName = FText::FromString(TEXT("Unnamed Relic"));

	/** The model for this fuse */
	UPROPERTY(EditAnywhere, Category = "Relic")
	UStaticMesh* RelicMesh = nullptr;

	/** Size of the model. 1 is the mesh's own size. */
	UPROPERTY(EditAnywhere, Category = "Relic")
	float MeshScale = 1.f;

	/** Seconds of lantern light this fuse gives */
	UPROPERTY(EditAnywhere, Category = "Relic")
	float FuelAmount = 30.f;

	/** Degrees per second the fuse turns */
	UPROPERTY(EditAnywhere, Category = "Relic")
	float SpinSpeed = 60.f;

	/** Widget used for the pickup note */
	UPROPERTY(EditDefaultsOnly, Category = "Relic")
	TSubclassOf<UPickupToastWidget> ToastClass;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
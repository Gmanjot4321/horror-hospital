#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExitZone.generated.h"

class UBoxComponent;

/**
 * Trigger area covering the exit door and the electric panel.
 * Walking into it asks the player to try the exit.
 */
UCLASS()
class FINALPROJECT_MANJOT_API AExitZone : public AActor
{
	GENERATED_BODY()

public:
	AExitZone();

protected:
	virtual void BeginPlay() override;

	/** Invisible box at the exit. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* Trigger;

	/** Runs when something enters the box */
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
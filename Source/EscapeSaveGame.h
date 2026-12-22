#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EscapeSaveGame.generated.h"

/**
 * Progress saved to disk between play sessions.
 * The player loads it on start and saves it after every win or death.
 * The main menu reads it to show the stats line.
 */
UCLASS()
class FINALPROJECT_MANJOT_API UEscapeSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Fastest escape in seconds. 0 means no escape yet. */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	float BestTime = 0.f;

	/** How many times the player has escaped */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 Wins = 0;

	/** How many times the player has died */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 Deaths = 0;

	/** Name of the save file on disk */
	static FString GetSlotName() { return TEXT("EscapeSave"); }
};
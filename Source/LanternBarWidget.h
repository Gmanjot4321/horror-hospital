#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LanternBarWidget.generated.h"

class UHorizontalBox;
class UImage;

/**
 * The lantern's fuel shown as a row of chunks, each worth a few seconds of light.
 * The chunks are created in code, so the bar adapts if the fuel cap changes.
 */
UCLASS()
class FINALPROJECT_MANJOT_API ULanternBarWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Row that holds the chunks. The widget Blueprint have a Horizontal Box with exactly this name. */
	UPROPERTY(meta = (BindWidget))
	UHorizontalBox* ChunkBox;

	/** Colour of a chunk that is still burning */
	UPROPERTY(EditAnywhere, Category = "Lantern Bar")
	FLinearColor LitColor = FLinearColor(1.f, 0.65f, 0.2f, 1.f);

	/** Colour of a chunk that has gone out */
	UPROPERTY(EditAnywhere, Category = "Lantern Bar")
	FLinearColor OutColor = FLinearColor(0.1f, 0.08f, 0.07f, 0.8f);

private:
	/** Clears the row and creates Count chunks */
	void RebuildChunks(int32 Count);

	UPROPERTY()
	TArray<UImage*> Chunks;
};
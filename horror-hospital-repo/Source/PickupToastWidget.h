#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PickupToastWidget.generated.h"

class UTextBlock;

/**
 * Short note shown when a fuse is picked up.
 * Fades in, holds, fades out while drifting upward, then removes itself.
 */
UCLASS()
class FINALPROJECT_MANJOT_API UPickupToastWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sets the text. Called by the fuse right after creating the widget. */
	void Setup(const FText& Title, const FText& Detail);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Named exactly TitleText in WBP_PickupToast */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TitleText;

	/** Named exactly DetailText in WBP_PickupToast */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* DetailText;

	/** Seconds to fade in */
	UPROPERTY(EditAnywhere, Category = "Toast")
	float FadeInTime = 0.2f;

	/** Seconds fully visible */
	UPROPERTY(EditAnywhere, Category = "Toast")
	float HoldTime = 1.8f;

	/** Seconds to fade out */
	UPROPERTY(EditAnywhere, Category = "Toast")
	float FadeOutTime = 0.6f;

private:
	/** Seconds since the toast appeared */
	float Age = 0.f;
};
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SubtitleWidget.generated.h"

class UTextBlock;

/**
 * Subtitle line shown while the player speaks.
 * The player calls ShowLine with the line's length, and the text fades in and out by itself.
 */
UCLASS()
class FINALPROJECT_MANJOT_API USubtitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows a line of text for Duration seconds, fading in and out */
	void ShowLine(const FText& Line, float Duration);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Named exactly LineText in WBP_Subtitle */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* LineText;

	/** Seconds to fade in and to fade out */
	UPROPERTY(EditAnywhere, Category = "Subtitle")
	float FadeTime = 0.25f;

private:
	float TimeLeft = 0.f;
	float TotalTime = 0.f;
};
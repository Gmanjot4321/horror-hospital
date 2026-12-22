#include "SubtitleWidget.h"
#include "Components/TextBlock.h"

void USubtitleWidget::ShowLine(const FText& Line, float Duration)
{
	if (LineText)
	{
		LineText->SetText(Line);
	}

	TotalTime = Duration;
	TimeLeft = Duration;

	// Visible, but never blocks the mouse. NativeTick fades it in from 0.
	SetRenderOpacity(0.f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USubtitleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (TimeLeft <= 0.f)
	{
		return;
	}
	TimeLeft -= InDeltaTime;

	// Fade in over the first FadeTime seconds and out over the last FadeTime seconds.
	// Multiplying the two gives one value that rises, holds at 1, then falls.
	const float Elapsed = TotalTime - TimeLeft;
	const float FadeIn = FMath::Clamp(Elapsed / FadeTime, 0.f, 1.f);
	const float FadeOut = FMath::Clamp(TimeLeft / FadeTime, 0.f, 1.f);
	SetRenderOpacity(FadeIn * FadeOut);

	if (TimeLeft <= 0.f)
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}
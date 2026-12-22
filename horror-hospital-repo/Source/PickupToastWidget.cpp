#include "PickupToastWidget.h"
#include "Components/TextBlock.h"

void UPickupToastWidget::Setup(const FText& Title, const FText& Detail)
{
	TitleText->SetText(Title);
	DetailText->SetText(Detail);

	// Start invisible; NativeTick fades it in
	SetRenderOpacity(0.f);
}

void UPickupToastWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	Age += InDeltaTime;
	const float Total = FadeInTime + HoldTime + FadeOutTime;

	// Fade in, hold, then fade out
	float Alpha = 1.f;
	if (Age < FadeInTime)
	{
		Alpha = Age / FadeInTime;
	}
	else if (Age > FadeInTime + HoldTime)
	{
		Alpha = 1.f - (Age - FadeInTime - HoldTime) / FadeOutTime;
	}
	SetRenderOpacity(FMath::Clamp(Alpha, 0.f, 1.f));

	// Drift upward a little over its life
	SetRenderTranslation(FVector2D(0.f, -24.f * FMath::Clamp(Age / Total, 0.f, 1.f)));

	if (Age >= Total)
	{
		RemoveFromParent();
	}
}
#include "LanternBarWidget.h"
#include "FinalProject_ManjotCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"

void ULanternBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(GetOwningPlayerPawn());
	if (!Player || !ChunkBox)
	{
		return;
	}

	// Build the chunks the first time, or if the fuel cap changes
	const int32 Total = Player->GetTotalChunks();
	if (Chunks.Num() != Total)
	{
		RebuildChunks(Total);
	}

	// Light the first chunks to match the fuel left, darken the rest
	const int32 Lit = Player->GetLitChunks();
	for (int32 i = 0; i < Chunks.Num(); ++i)
	{
		Chunks[i]->SetColorAndOpacity(i < Lit ? LitColor : OutColor);
	}
}

void ULanternBarWidget::RebuildChunks(int32 Count)
{
	ChunkBox->ClearChildren();
	Chunks.Reset();

	for (int32 i = 0; i < Count; ++i)
	{
		UImage* Chunk = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Chunk->SetColorAndOpacity(OutColor);

		// Each chunk gets an equal share of the row, with a small gap between them
		UHorizontalBoxSlot* BoxSlot = ChunkBox->AddChildToHorizontalBox(Chunk);
		BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BoxSlot->SetPadding(FMargin(2.f));

		Chunks.Add(Chunk);
	}
}
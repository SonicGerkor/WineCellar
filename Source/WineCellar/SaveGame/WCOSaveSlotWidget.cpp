// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSaveSlotWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void UWCOSaveSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Slot)
	{
		Btn_Slot->OnClicked.AddDynamic(this, &UWCOSaveSlotWidget::HandleSlotClicked);
	}
}

void UWCOSaveSlotWidget::SetupSlot(int32 InSlotIndex, bool bIsPopulated, const FString& SaveName, int32 SommelierRank)
{
	AssignedSlotIndex = InSlotIndex;

	if (bIsPopulated)
	{
		if (Text_SaveName) Text_SaveName->SetText(FText::FromString(SaveName));
		
		if (Text_RankInfo) 
		{
			const FString RankString = FString::Printf(TEXT("Sommelier Rank: %d"), SommelierRank);
			Text_RankInfo->SetText(FText::FromString(RankString));
			Text_RankInfo->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
	else
	{
		if (Text_SaveName) Text_SaveName->SetText(FText::FromString(TEXT("Empty Slot")));
		if (Text_RankInfo) Text_RankInfo->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UWCOSaveSlotWidget::HandleSlotClicked()
{
	// Broadcast to anyone listening (the parent menu) that this slot was clicked
	OnSlotClicked.Broadcast(AssignedSlotIndex);
}

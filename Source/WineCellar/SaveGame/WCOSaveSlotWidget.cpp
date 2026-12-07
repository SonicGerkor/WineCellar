// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSaveSlotWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"

void UWCOSaveSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Slot) Btn_Slot->OnClicked.AddDynamic(this, &UWCOSaveSlotWidget::HandleSlotClicked);
	if (Btn_Delete) Btn_Delete->OnClicked.AddDynamic(this, &UWCOSaveSlotWidget::HandleDeleteClicked);
}

void UWCOSaveSlotWidget::SetupSlot(int32 InSlotIndex, bool bIsPopulated, bool bIsLoadMode, const FString& SaveName, int32 SommelierRank, const FString& GameMode)
{
	AssignedSlotIndex = InSlotIndex;

	if (bIsPopulated)
	{
		if (Text_SaveName) Text_SaveName->SetText(FText::FromString(SaveName));
		
		if (Text_GameMode)
		{
			// Translate the internal suffix back to a clean UI string
			FString ModeDisplayName = TEXT("Per Bottle Type");
			if (GameMode == TEXT("Grape")) ModeDisplayName = TEXT("Per Grape Variety");
			else if (GameMode == TEXT("Region")) ModeDisplayName = TEXT("Per Region");

			Text_GameMode->SetText(FText::FromString(FString::Printf(TEXT("- Mode: %s"), *ModeDisplayName)));
			Text_GameMode->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		
		if (Text_RankInfo) 
		{
			const FString RankString = FString::Printf(TEXT("Sommelier Rank: %d"), SommelierRank);
			Text_RankInfo->SetText(FText::FromString(RankString));
			Text_RankInfo->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		
		if (Btn_Slot) Btn_Slot->SetIsEnabled(bIsLoadMode);
		
		if (Overlay_Delete) Overlay_Delete->SetVisibility(ESlateVisibility::Visible);
		if (SizeBox_Delete) SizeBox_Delete->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		if (Text_SaveName) Text_SaveName->SetText(FText::FromString(TEXT("Empty Slot")));
		if (Text_GameMode) Text_GameMode->SetVisibility(ESlateVisibility::Collapsed);
		if (Text_RankInfo) Text_RankInfo->SetVisibility(ESlateVisibility::Collapsed);
		if (Overlay_Delete) Overlay_Delete->SetVisibility(ESlateVisibility::Collapsed);
		if (SizeBox_Delete) SizeBox_Delete->SetVisibility(ESlateVisibility::Collapsed);
		if (Btn_Slot) Btn_Slot->SetIsEnabled(!bIsLoadMode);
	}
}

void UWCOSaveSlotWidget::HandleSlotClicked()
{
	// Broadcast to anyone listening (the parent menu) that this slot was clicked
	OnSlotClicked.Broadcast(AssignedSlotIndex);
}

void UWCOSaveSlotWidget::HandleDeleteClicked()
{
	OnSlotDeleted.Broadcast(AssignedSlotIndex);
}

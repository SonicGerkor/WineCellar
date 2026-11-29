// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSaveMenuWidget.h"
#include "WCOSaveSlotWidget.h"
#include "WCOSaveGame.h"
#include "WCOSavePromptWidget.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/UI/WCOButtonWidget.h"

void UWCOSaveMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnBackClicked);

	// Bind the listener to all three slots
	if (Slot_1) Slot_1->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);
	if (Slot_2) Slot_2->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);
	if (Slot_3) Slot_3->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);

	// Populate the slots from the hard drive
	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		UWCOSaveSlotWidget* SlotsArray[3] = { Slot_1, Slot_2, Slot_3 };

		for (int32 i = 0; i < 3; i++)
		{
			const int32 ActualSlotIndex = i + 1; // Slots are 1, 2, 3
			FString TargetSlotString = FString::Printf(TEXT("CellarSlot_%d"), ActualSlotIndex);

			if (UGameplayStatics::DoesSaveGameExist(TargetSlotString, 0))
			{
				if (const UWCOSaveGame* LoadedSave = Cast<UWCOSaveGame>(UGameplayStatics::LoadGameFromSlot(TargetSlotString, 0)))
				{
					SlotsArray[i]->SetupSlot(ActualSlotIndex, true, LoadedSave->SaveSlotName, LoadedSave->SommelierRank);
				}
			}
			else
			{
				SlotsArray[i]->SetupSlot(ActualSlotIndex, false);
			}
		}
	}
}

void UWCOSaveMenuWidget::OnAnySlotClicked(int32 ClickedSlotIndex)
{
	const FString TargetSlotString = FString::Printf(TEXT("CellarSlot_%d"), ClickedSlotIndex);

	// SCENARIO A: The slot already has data. Just load it!
	if (UGameplayStatics::DoesSaveGameExist(TargetSlotString, 0))
	{
		if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
		{
			GI->LoadGame(ClickedSlotIndex);
			UGameplayStatics::OpenLevel(this, FName("Map_Cellar_01"));
		}
	}
	// SCENARIO B: The slot is empty. Prompt for a new name!
	else
	{
		if (SavePromptClass)
		{
			if (UWCOSavePromptWidget* PromptWidget = CreateWidget<UWCOSavePromptWidget>(GetWorld(), SavePromptClass))
			{
				PromptWidget->SetupPrompt(ClickedSlotIndex);
				
				// Add it to the screen (it will draw directly over the Save Menu)
				PromptWidget->AddToViewport(99); 
			}
		}
	}
}

void UWCOSaveMenuWidget::OnBackClicked()
{
	RemoveFromParent();
}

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

	// Bind the listener to all three slotsif (Slot_1) 
	if (Slot_1)
	{
		Slot_1->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);
		Slot_1->OnSlotDeleted.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotDeleted);
	}
	if (Slot_2) 
	{
		Slot_2->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);
		Slot_2->OnSlotDeleted.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotDeleted);
	}
	if (Slot_3) 
	{
		Slot_3->OnSlotClicked.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotClicked);
		Slot_3->OnSlotDeleted.AddDynamic(this, &UWCOSaveMenuWidget::OnAnySlotDeleted);
	}
}

void UWCOSaveMenuWidget::InitializeMenu(bool bInLoadMode)
{
	bIsLoadMode = bInLoadMode;

	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		UWCOSaveSlotWidget* SlotsArray[3] = { Slot_1, Slot_2, Slot_3 };

		for (int32 i = 0; i < 3; i++)
		{
			const int32 ActualSlotIndex = i + 1; 
			FString TargetSlotString = FString::Printf(TEXT("CellarSlot_%d"), ActualSlotIndex);

			if (UGameplayStatics::DoesSaveGameExist(TargetSlotString, 0))
			{
				if (const UWCOSaveGame* LoadedSave = Cast<UWCOSaveGame>(UGameplayStatics::LoadGameFromSlot(TargetSlotString, 0)))
				{
					// Pass bIsLoadMode
					SlotsArray[i]->SetupSlot(ActualSlotIndex, true, bIsLoadMode, LoadedSave->SaveSlotName, LoadedSave->SommelierRank, LoadedSave->SelectedGameMode);
				}
			}
			else
			{
				// Pass bIsLoadMode
				SlotsArray[i]->SetupSlot(ActualSlotIndex, false, bIsLoadMode);
			}
		}
	}
}

void UWCOSaveMenuWidget::OnAnySlotClicked(int32 ClickedSlotIndex)
{
	const FString TargetSlotString = FString::Printf(TEXT("CellarSlot_%d"), ClickedSlotIndex);
	const bool bSaveExists = UGameplayStatics::DoesSaveGameExist(TargetSlotString, 0);

	if (bIsLoadMode)
	{
		// ONLY load if we are in Load mode and the save exists
		if (bSaveExists)
		{
			if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
			{
				GI->LoadAndPlayGame(ClickedSlotIndex);
			}
		}
	}
	else
	{
		// ONLY prompt for new game if we are in New Game mode and the slot is empty
		if (!bSaveExists)
		{
			if (SavePromptClass)
			{
				if (UWCOSavePromptWidget* PromptWidget = CreateWidget<UWCOSavePromptWidget>(GetWorld(), SavePromptClass))
				{
					PromptWidget->SetupPrompt(ClickedSlotIndex);
					PromptWidget->AddToViewport(99); 
				}
			}
		}
	}
}

void UWCOSaveMenuWidget::OnAnySlotDeleted(int32 ClickedSlotIndex)
{
	const FString TargetSlotString = FString::Printf(TEXT("CellarSlot_%d"), ClickedSlotIndex);

	if (UGameplayStatics::DoesSaveGameExist(TargetSlotString, 0))
	{
		UGameplayStatics::DeleteGameInSlot(TargetSlotString, 0);

		UWCOSaveSlotWidget* SlotsArray[3] = { Slot_1, Slot_2, Slot_3 };
		if (ClickedSlotIndex >= 1 && ClickedSlotIndex <= 3)
		{
			// Remember to pass bIsLoadMode here too so it updates to the correct button state
			SlotsArray[ClickedSlotIndex - 1]->SetupSlot(ClickedSlotIndex, false, bIsLoadMode);
		}
	}
}

void UWCOSaveMenuWidget::OnBackClicked()
{
	OnMenuClosed.Broadcast();
	RemoveFromParent();
}

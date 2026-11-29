// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSavePromptWidget.h"
#include "Components/EditableTextBox.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/UI/WCOButtonWidget.h"

void UWCOSavePromptWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Confirm) Btn_Confirm->OnClicked.AddDynamic(this, &UWCOSavePromptWidget::OnConfirmClicked);
	if (Btn_Cancel) Btn_Cancel->OnClicked.AddDynamic(this, &UWCOSavePromptWidget::OnCancelClicked);
}

void UWCOSavePromptWidget::SetupPrompt(int32 InSlotIndex)
{
	TargetSlotIndex = InSlotIndex;
	
	if (Input_SaveName)
	{
		Input_SaveName->SetText(FText::GetEmpty());
		Input_SaveName->SetKeyboardFocus();
	}
}

void UWCOSavePromptWidget::OnConfirmClicked()
{
	if (TargetSlotIndex != -1 && Input_SaveName)
	{
		FString NewSaveName = Input_SaveName->GetText().ToString();
		
		// Fallback: If they click Confirm without typing anything, give it a default name
		if (NewSaveName.IsEmpty())
		{
			NewSaveName = FString::Printf(TEXT("Cellar Slot %d"), TargetSlotIndex);
		}

		if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
		{
			// Create the file on the hard drive
			GI->CreateNewGame(TargetSlotIndex, NewSaveName);

			// Immediately transition to the actual gameplay map!
			UGameplayStatics::OpenLevel(this, FName("Map_Cellar_01"));
		}
	}
}

void UWCOSavePromptWidget::OnCancelClicked()
{
	// Simply destroy the popup and return to the Save Menu
	RemoveFromParent();
}
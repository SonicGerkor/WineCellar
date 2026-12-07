// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSavePromptWidget.h"

#include "Components/Border.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/UI/WCOButtonWidget.h"

void UWCOSavePromptWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Confirm) Btn_Confirm->OnClicked.AddDynamic(this, &UWCOSavePromptWidget::OnConfirmClicked);
	if (Btn_Cancel) Btn_Cancel->OnClicked.AddDynamic(this, &UWCOSavePromptWidget::OnCancelClicked);
	if (Input_SaveName) Input_SaveName->OnTextChanged.AddDynamic(this, &UWCOSavePromptWidget::OnSaveNameTextChanged);
}

void UWCOSavePromptWidget::SetupPrompt(int32 InSlotIndex)
{
	TargetSlotIndex = InSlotIndex;
	
	if (Input_SaveName)
	{
		Input_SaveName->SetText(FText::GetEmpty());
		Input_SaveName->SetKeyboardFocus();
	}
	
	if (Btn_Confirm)
	{
		Btn_Confirm->SetIsEnabled(false);
	}
	
	if (Dropdown_GameMode)
	{
		Dropdown_GameMode->ClearOptions();
		Dropdown_GameMode->AddOption(TEXT("Per Grape Variety"));
		Dropdown_GameMode->AddOption(TEXT("Per Region"));
		Dropdown_GameMode->AddOption(TEXT("Per Bottle Type"));
		Dropdown_GameMode->SetSelectedIndex(0);
	}
}

void UWCOSavePromptWidget::OnSaveNameTextChanged(const FText& Text)
{
	// Check if the string is completely empty (ignoring spaces so they can't bypass it with the spacebar)
	const bool bIsEmpty = FText::TrimPrecedingAndTrailing(Text).IsEmpty();

	if (Btn_Confirm)
	{
		// Disable the custom button widget if the text box is empty
		Btn_Confirm->SetIsEnabled(!bIsEmpty);
	}

	if (Border_SaveName)
	{
		// Flash a red border if invalid, or a clear/transparent border if valid
		const FLinearColor OutlineColor = bIsEmpty ? FLinearColor::Red : FLinearColor(0.f, 0.f, 0.f, 0.f);
		Border_SaveName->SetBrushColor(OutlineColor);
	}
}

void UWCOSavePromptWidget::OnConfirmClicked()
{
	if (TargetSlotIndex != -1 && Input_SaveName)
	{
		FString NewSaveName = Input_SaveName->GetText().ToString();
		if (NewSaveName.IsEmpty()) 
		{
			NewSaveName = FString::Printf(TEXT("Cellar Slot %d"), TargetSlotIndex);
		}

		// 1. Set a default internal suffix to prevent map load errors
		FString InternalModeSuffix = TEXT("Bottle"); 
		
		// 2. Read what the player actually selected in the UI
		if (Dropdown_GameMode)
		{
			const FString SelectedUIString = Dropdown_GameMode->GetSelectedOption();

			// 3. Translate the UI string to the exact Game Mode class suffix
			if (SelectedUIString == TEXT("Per Grape Variety"))
			{
				InternalModeSuffix = TEXT("Grape");
			}
			else if (SelectedUIString == TEXT("Per Region"))
			{
				InternalModeSuffix = TEXT("Region");
			}
		}

		// 4. Pass the translation to the Game Instance
		if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
		{
			GI->CreateNewGame(TargetSlotIndex, NewSaveName, InternalModeSuffix); 
		}
	}
}

void UWCOSavePromptWidget::OnCancelClicked()
{
	// Simply destroy the popup and return to the Save Menu
	RemoveFromParent();
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSkillMenuWidget.h"
#include "WCOSkillButtonWidget.h"
#include "WCOButtonWidget.h"
#include "Components/WrapBox.h"
#include "Components/TextBlock.h"
#include "WineCellar/Character/WCOSkillTypes.h"
#include "Input/Reply.h"

void UWCOSkillMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Upgrade) Btn_Upgrade->OnClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnUpgradeClicked);
	if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnBackClicked);

	// Hide the detail text until a player clicks a skill
	if (Text_DetailName) Text_DetailName->SetText(FText::GetEmpty());
	if (Text_DetailDesc) Text_DetailDesc->SetText(FText::GetEmpty());
	if (Text_UpgradeCost) Text_UpgradeCost->SetText(FText::GetEmpty());

	PopulateGrid();
}

void UWCOSkillMenuWidget::PopulateGrid()
{
	if (!SkillDatabase || !SkillGrid || !SkillButtonClass) return;

	SkillGrid->ClearChildren();

	// Fetch all row names from the CSV table
	TArray<FName> RowNames = SkillDatabase->GetRowNames();
	static const FString ContextString(TEXT("Skill Menu Grid"));

	for (FName RowName : RowNames)
	{
		const FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(RowName, ContextString);
		if (SkillData)
		{
			// Spawn a new Skill Button
			UWCOSkillButtonWidget* NewSkillBtn = CreateWidget<UWCOSkillButtonWidget>(GetWorld(), SkillButtonClass);
			if (NewSkillBtn)
			{
				// We will pull the CurrentLevel dynamically from the SkillComponent later. Defaulting to 0.
				const int32 CurrentLevel = 0; 
				
				NewSkillBtn->InitializeSkillButton(RowName, *SkillData, CurrentLevel);
				
				// Subscribe to the button's click event
				NewSkillBtn->OnSkillButtonClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnSkillSelected);
				
				SkillGrid->AddChildToWrapBox(NewSkillBtn);
			}
		}
	}
}

void UWCOSkillMenuWidget::OnSkillSelected(FName SelectedRowName)
{
	CurrentlySelectedRow = SelectedRowName;
	
	// 1. Visually update all buttons in the grid (turn off others, turn on the clicked one)
	TArray<UWidget*> AllGridItems = SkillGrid->GetAllChildren();
	for (UWidget* Child : AllGridItems)
	{
		if (UWCOSkillButtonWidget* SkillBtn = Cast<UWCOSkillButtonWidget>(Child))
		{
			SkillBtn->SetSelectedState(SkillBtn->AssignedRowName == CurrentlySelectedRow);
		}
	}

	// 2. Fetch the data to update the text panel on the side
	if (SkillDatabase)
	{
		static const FString ContextString(TEXT("Skill Selection"));
		if (FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(CurrentlySelectedRow, ContextString))
		{
			if (Text_DetailName) Text_DetailName->SetText(SkillData->SkillName);
			if (Text_DetailDesc) Text_DetailDesc->SetText(SkillData->Description);
			
			// We will calculate exact XP cost formulas based on level later
			FString CostStr = FString::Printf(TEXT("Cost: %d XP"), SkillData->BaseXPCost);
			if (Text_UpgradeCost) Text_UpgradeCost->SetText(FText::FromString(CostStr));
		}
	}
}

void UWCOSkillMenuWidget::OnUpgradeClicked()
{
	if (CurrentlySelectedRow == NAME_None) return;

	// TODO: Tell the WCOSkillComponent to spend XP and increment the level!
	UE_LOG(LogTemp, Warning, TEXT("Attempting to upgrade: %s"), *CurrentlySelectedRow.ToString());
}

void UWCOSkillMenuWidget::OnBackClicked()
{
	RemoveFromParent();
}

FReply UWCOSkillMenuWidget::NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right || InKeyEvent.GetKey() == EKeys::Escape)
	{
		OnBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(MyGeometry, InKeyEvent);
}

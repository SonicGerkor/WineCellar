// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSkillMenuWidget.h"
#include "WCOSkillButtonWidget.h"
#include "WCOButtonWidget.h"
#include "Components/WrapBox.h"
#include "Components/TextBlock.h"
#include "WineCellar/Character/WCOSkillTypes.h"
#include "Input/Reply.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Controller/WCOPlayerController.h"
#include "WineCellar/Skills/WCOSkillComponent.h"

void UWCOSkillMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Upgrade) Btn_Upgrade->OnClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnUpgradeClicked);
	if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnBackClicked);

	// Hide the detail text until a player clicks a skill
	if (Text_DetailName) Text_DetailName->SetText(FText::GetEmpty());
	if (Text_DetailDesc) Text_DetailDesc->SetText(FText::GetEmpty());
	if (Text_UpgradeCost) Text_UpgradeCost->SetText(FText::GetEmpty());
	
	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		PlayerSkillComp = PlayerPawn->FindComponentByClass<UWCOSkillComponent>();
		
		if (PlayerSkillComp)
		{
			// Listen for successful upgrades and XP changes
			PlayerSkillComp->OnSkillLeveledUp.AddDynamic(this, &UWCOSkillMenuWidget::HandleSkillLeveledUp);
			
			// NEW: Bind the XP listener
			PlayerSkillComp->OnXPChanged.AddDynamic(this, &UWCOSkillMenuWidget::OnXPUpdated);
			
			// NEW: Set the initial text value the moment the menu opens
			OnXPUpdated(PlayerSkillComp->CurrentXP);
		}
	}

	PopulateGrid();
}

void UWCOSkillMenuWidget::PopulateGrid()
{
	if (!SkillDatabase || !SkillGrid || !SkillButtonClass) return;

	SkillGrid->ClearChildren();
	TArray<FName> RowNames = SkillDatabase->GetRowNames();
	static const FString ContextString(TEXT("Skill Menu Grid"));

	for (const FName RowName : RowNames)
	{
		const FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(RowName, ContextString);
		if (SkillData)
		{
			UWCOSkillButtonWidget* NewSkillBtn = CreateWidget<UWCOSkillButtonWidget>(GetWorld(), SkillButtonClass);
			if (NewSkillBtn)
			{
				// 2. Fetch the ACTUAL level from the Skill Component (Defaults to 0 if not found)
				int32 CurrentLevel = 0;
				if (PlayerSkillComp)
				{
					CurrentLevel = PlayerSkillComp->GetSkillLevel(RowName);
				}
				
				NewSkillBtn->InitializeSkillButton(RowName, *SkillData, CurrentLevel);
				NewSkillBtn->OnSkillButtonClicked.AddDynamic(this, &UWCOSkillMenuWidget::OnSkillSelected);
				
				SkillGrid->AddChildToWrapBox(NewSkillBtn);
			}
		}
	}
}

void UWCOSkillMenuWidget::OnSkillSelected(FName SelectedRowName)
{
	CurrentlySelectedRow = SelectedRowName;
	
	TArray<UWidget*> AllGridItems = SkillGrid->GetAllChildren();
	for (UWidget* Child : AllGridItems)
	{
		if (UWCOSkillButtonWidget* SkillBtn = Cast<UWCOSkillButtonWidget>(Child))
		{
			SkillBtn->SetSelectedState(SkillBtn->AssignedRowName == CurrentlySelectedRow);
		}
	}

	if (SkillDatabase)
	{
		static const FString ContextString(TEXT("Skill Selection"));
		if (const FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(CurrentlySelectedRow, ContextString))
		{
			if (Text_DetailName) Text_DetailName->SetText(SkillData->SkillName);
			if (Text_DetailDesc) Text_DetailDesc->SetText(SkillData->Description);
			
			// 3. Calculate dynamic cost based on current level
			int32 CurrentLevel = PlayerSkillComp ? PlayerSkillComp->GetSkillLevel(CurrentlySelectedRow) : 0;
			
			if (CurrentLevel >= SkillData->MaxLevel)
			{
				CurrentlySelectedCost = 0; // Or -1 to flag as maxed
				if (Text_UpgradeCost) Text_UpgradeCost->SetText(FText::FromString(TEXT("MAX LEVEL")));
			}
			else
			{
				// Example formula: BaseCost + (Level * 50). Adjust math to match your FSkillData struct!
				CurrentlySelectedCost = SkillData->BaseXPCost + (CurrentLevel * 50);

				const FString CostStr = FString::Printf(TEXT("Cost: %d XP"), CurrentlySelectedCost);
				if (Text_UpgradeCost) Text_UpgradeCost->SetText(FText::FromString(CostStr));
			}
		}
	}
}

void UWCOSkillMenuWidget::OnUpgradeClicked()
{
	if (CurrentlySelectedRow == NAME_None || !PlayerSkillComp || CurrentlySelectedCost <= 0) return;

	// 4. Ask the component to buy it
	const bool bSuccess = PlayerSkillComp->TryPurchaseSkill(CurrentlySelectedRow, CurrentlySelectedCost);

	if (bSuccess)
	{
		// Play success sound
		UE_LOG(LogTemp, Warning, TEXT("Successfully upgraded: %s"), *CurrentlySelectedRow.ToString());
	}
	else
	{
		// Play error / denied sound (Not enough XP)
		UE_LOG(LogTemp, Warning, TEXT("Failed to upgrade (Not enough XP): %s"), *CurrentlySelectedRow.ToString());
	}
}

void UWCOSkillMenuWidget::OnBackClicked()
{
	if (AWCOPlayerController* PC = Cast<AWCOPlayerController>(GetOwningPlayer()))
	{
		PC->ToggleSkillMenu();
	}
	else
	{
		RemoveFromParent();
	}
}

void UWCOSkillMenuWidget::HandleSkillLeveledUp(const FName SkillName, const int32 NewLevel)
{
	// 5. Update the visual level on the specific button that just leveled up
	TArray<UWidget*> AllGridItems = SkillGrid->GetAllChildren();
	for (UWidget* Child : AllGridItems)
	{
		if (UWCOSkillButtonWidget* SkillBtn = Cast<UWCOSkillButtonWidget>(Child))
		{
			if (SkillBtn->AssignedRowName == SkillName)
			{
				// Find max level from table to pass into the refresh function
				static const FString ContextString(TEXT("Refresh Level"));
				if (const FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(SkillName, ContextString))
				{
					SkillBtn->RefreshLevelDisplay(NewLevel, SkillData->MaxLevel);
				}
				break;
			}
		}
	}

	// 6. Refresh the detail panel so the cost updates to the NEXT level's cost
	if (CurrentlySelectedRow == SkillName)
	{
		OnSkillSelected(SkillName);
	}
}

void UWCOSkillMenuWidget::OnXPUpdated(int32 NewTotalXP)
{
	if (Text_TotalPlayerXP)
	{
		const FString XPString = FString::Printf(TEXT("Available XP: %d"), NewTotalXP);
		Text_TotalPlayerXP->SetText(FText::FromString(XPString));
	}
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

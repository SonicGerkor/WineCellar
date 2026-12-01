// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSkillButtonWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UWCOSkillButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Hitbox)
	{
		Btn_Hitbox->OnClicked.AddDynamic(this, &UWCOSkillButtonWidget::OnInternalButtonClicked);
	}

	SetSelectedState(false);
}

void UWCOSkillButtonWidget::InitializeSkillButton(FName InRowName, const FSkillData& SkillData, int32 CurrentLevel)
{
	AssignedRowName = InRowName;

	if (Text_SkillName) Text_SkillName->SetText(SkillData.SkillName);
	
	if (Text_Level)
	{
		FString LevelString = FString::Printf(TEXT("Lvl %d / %d"), CurrentLevel, SkillData.MaxLevel);
		Text_Level->SetText(FText::FromString(LevelString));
	}

	if (Img_SkillIcon && SkillData.SkillIcon)
	{
		Img_SkillIcon->SetBrushFromTexture(SkillData.SkillIcon);
	}
}

void UWCOSkillButtonWidget::SetSelectedState(const bool bIsSelected)
{
	if (Img_SelectionHighlight)
	{
		// Shows/Hides a border or highlight image behind the button
		Img_SelectionHighlight->SetVisibility(bIsSelected ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
	}
}

void UWCOSkillButtonWidget::RefreshLevelDisplay(const int32 NewLevel, const int32 MaxLevel)
{
	if (Text_Level)
	{
		const FString LevelString = FString::Printf(TEXT("Lvl %d / %d"), NewLevel, MaxLevel);
		Text_Level->SetText(FText::FromString(LevelString));
	}
}

void UWCOSkillButtonWidget::OnInternalButtonClicked()
{
	// Tell the parent menu that this specific skill was selected
	OnSkillButtonClicked.Broadcast(AssignedRowName);
}

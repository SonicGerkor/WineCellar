// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOMasterUI.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Skills/WCOSkillComponent.h"

void UWCOMasterUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (Txt_TotalXP) Txt_TotalXP->SetText(FText::FromString(TEXT("0")));
	
	// Default to Keyboard & Mouse prompts on startup
	UpdateInputPrompts(false);

	// Hook into the player's Skill Component to listen for XP changes
	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UWCOSkillComponent* SkillComp = PlayerPawn->FindComponentByClass<UWCOSkillComponent>())
		{
			SkillComp->OnXPChanged.AddDynamic(this, &UWCOMasterUI::UpdateXPDisplay);
			
			// Set initial value immediately
			UpdateXPDisplay(SkillComp->CurrentXP);
		}
	}
}

void UWCOMasterUI::UpdateXPDisplay(int32 NewTotalXP)
{
	if (Txt_TotalXP)
	{
		Txt_TotalXP->SetText(FText::FromString(FString::FromInt(NewTotalXP)));
	}
}

void UWCOMasterUI::UpdateInventoryDisplay(int32 CurrentHeld, int32 MaxCapacity)
{
	if (Txt_CarryCapacity)
	{
		const FString CapacityStr = FString::Printf(TEXT("%d / %d"), CurrentHeld, MaxCapacity);
		Txt_CarryCapacity->SetText(FText::FromString(CapacityStr));
	}
}

void UWCOMasterUI::UpdateInputPrompts(bool bIsGamepad)
{
	if (Txt_InteractKey)
	{
		Txt_InteractKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ X ]") : TEXT("[ E ]")));
	}

	if (Txt_JumpKey)
	{
		Txt_JumpKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ A ]") : TEXT("[ Space ]")));
	}

	if (Txt_SkillMenuKey)
	{
		Txt_SkillMenuKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ Y ]") : TEXT("[ T ]")));
	}
}

void UWCOMasterUI::PushWidgetToOverlay(UUserWidget* NewWidget)
{
	if (ActiveViewOverlay && NewWidget)
	{
		ActiveViewOverlay->ClearChildren();

		if (UOverlaySlot* NewSlot = ActiveViewOverlay->AddChildToOverlay(NewWidget))
		{
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
}

void UWCOMasterUI::ClearOverlay()
{
	if (ActiveViewOverlay)
	{
		ActiveViewOverlay->ClearChildren();
	}
}

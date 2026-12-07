// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOMasterUI.h"

#include "WCOInventoryItemWidget.h"
#include "WCOPauseMenuWidget.h"
#include "WCOSettingsMenuWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/Character/WCOCharacter.h"
#include "WineCellar/Shelf/WCOShelfBase.h"
#include "WineCellar/Skills/WCOSkillComponent.h"

void UWCOMasterUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (Txt_TotalXP) Txt_TotalXP->SetText(FText::FromString(TEXT("0")));
	
	// Default to Keyboard & Mouse prompts on startup
	UpdateInputPrompts(false);
	
	if (PauseMenuWidget)
	{
		PauseMenuWidget->ParentMasterUI = this;
		PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->ParentMasterUI = this;
		SettingsMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Hook into the player's Skill Component to listen for XP changes
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		// Bind the XP
		if (UWCOSkillComponent* SkillComp = PlayerPawn->FindComponentByClass<UWCOSkillComponent>())
		{
			SkillComp->OnXPChanged.AddDynamic(this, &UWCOMasterUI::UpdateXPDisplay);
			UpdateXPDisplay(SkillComp->CurrentXP);
		}

		// Bind the Inventory Array!
		if (AWCOCharacter* WCOChar = Cast<AWCOCharacter>(PlayerPawn))
		{
			WCOChar->OnInventoryChanged.AddDynamic(this, &UWCOMasterUI::UpdateInventoryDisplay);
			
			// Set initial HUD text right when the game starts
			UpdateInventoryDisplay(0, WCOChar->GetMaxCarryCapacity(), TArray<AWCOBottleBase*>());
		}
	}
	
	FTimerHandle InitTimer;
	GetWorld()->GetTimerManager().SetTimer(InitTimer, this, &UWCOMasterUI::RefreshProgressText, 0.2f, false);
}

void UWCOMasterUI::UpdateXPDisplay(int32 NewTotalXP)
{
	if (Txt_TotalXP)
	{
		Txt_TotalXP->SetText(FText::FromString(FString::FromInt(NewTotalXP)));
	}
}

void UWCOMasterUI::UpdateInventoryDisplay(int32 CurrentHeld, int32 MaxCapacity, const TArray<AWCOBottleBase*>& HeldItems)
{
	// 1. Update the capacity text (e.g., "2 / 5")
	if (Txt_CarryCapacity)
	{
		const FString CapacityStr = FString::Printf(TEXT("%d / %d"), CurrentHeld, MaxCapacity);
		Txt_CarryCapacity->SetText(FText::FromString(CapacityStr));
	}

	// 2. Rebuild the list of names
	if (Scroll_InventoryList && InventoryItemClass)
	{
		Scroll_InventoryList->ClearChildren();

		// Loop backwards so the most recently picked up bottle (the one you will place next) is at the TOP of the list!
		for (int32 i = HeldItems.Num() - 1; i >= 0; --i)
		{
			if (AWCOBottleBase* Bottle = HeldItems[i])
			{
				if (UWCOInventoryItemWidget* NewEntry = CreateWidget<UWCOInventoryItemWidget>(this, InventoryItemClass))
				{
					// Get the actual name from your DB struct!
					FString BottleName = Bottle->GetBottleData().BrandName;
					NewEntry->SetBottleName(BottleName);
					Scroll_InventoryList->AddChild(NewEntry);
				}
			}
		}
	}
}

void UWCOMasterUI::ToggleGameplayElements(bool bShow)
{
	if (GameplayContainer)
	{
		// Use SelfHitTestInvisible so the UI doesn't block mouse clicks in the world
		GameplayContainer->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UWCOMasterUI::UpdateInputPrompts(bool bIsGamepad)
{
	if (Txt_InteractKey)
	{
		Txt_InteractKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ X ] Grab/Place") : TEXT("[ E ] Grab/Place")));
	}

	if (Txt_JumpKey)
	{
		Txt_JumpKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ A ] Jump") : TEXT("[ Space ] Jump")));
	}

	if (Txt_SkillMenuKey)
	{
		Txt_SkillMenuKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ Y ] Upgrade Skills") : TEXT("[ T ] Upgrade Skills")));
	}
	
	if (Txt_CrouchKey)
	{
		Txt_CrouchKey->SetText(FText::FromString(bIsGamepad ? TEXT("[ RSB ] Crouch") : TEXT("[ C ] Crouch")));
	}
}

void UWCOMasterUI::OpenSettingsMenu()
{
	if (PauseMenuWidget) 
	{
		PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->SetVisibility(ESlateVisibility::Visible);
		
		// Focus for gamepad support
		if (APlayerController* PC = GetOwningPlayer())
		{
			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(SettingsMenuWidget->TakeWidget());
			PC->SetInputMode(InputMode);
		}
	}
}

void UWCOMasterUI::ShowAutosaveIndicator()
{
	if (AutosaveOverlay)
	{
		AutosaveOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		
		// Hide it exactly 2 seconds from now
		GetWorld()->GetTimerManager().SetTimer(AutosaveUITimerHandle, this, &UWCOMasterUI::HideAutosaveIndicator, 2.0f, false);
	}
}

void UWCOMasterUI::HideAutosaveIndicator()
{
	if (AutosaveOverlay)
	{
		AutosaveOverlay->SetVisibility(ESlateVisibility::Hidden);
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

void UWCOMasterUI::TogglePauseMenu()
{
	if (!PauseMenuWidget) return;

	APlayerController* PC = GetOwningPlayer();
	if (!PC) return;

	// Check if the game is currently frozen
	const bool bIsPaused = UGameplayStatics::IsGamePaused(this);

	if (bIsPaused)
	{
		// RESUME GAME
		UGameplayStatics::SetGamePaused(this, false);
		PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	else
	{
		// PAUSE GAME
		UGameplayStatics::SetGamePaused(this, true);
		PauseMenuWidget->SetVisibility(ESlateVisibility::Visible);
		
		PC->SetShowMouseCursor(true);
		
		// Focus the UI so gamepad/keyboard navigation works instantly
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
		PC->SetInputMode(InputMode);
	}
}

void UWCOMasterUI::RefreshProgressText()
{
	if (const APawn* PlayerPawn = GetOwningPlayerPawn())
	{
		if (const UWCOSkillComponent* SkillComp = PlayerPawn->FindComponentByClass<UWCOSkillComponent>())
		{
			if (Txt_TotalXP)
			{
				Txt_TotalXP->SetText(FText::FromString(FString::Printf(TEXT("%d XP"), SkillComp->CurrentXP)));
			}
		}
	}

	// 2. Count World Progress (Shelves & Bottles)
	TArray<AActor*> FoundShelves;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), FoundShelves);

	const int32 TotalShelves = FoundShelves.Num();
	int32 CompletedShelves = 0;
	int32 TotalBottleCapacity = 0;
	int32 PlacedBottles = 0;

	for (AActor* Actor : FoundShelves)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			if (Shelf->IsShelfComplete()) CompletedShelves++;

			TotalBottleCapacity += Shelf->GridSlots.Num();
			
			for (const FCellarSlot& CellarSlot : Shelf->GridSlots)
			{
				if (CellarSlot.bIsOccupied)
				{
					PlacedBottles++;
				}
			}
		}
	}

	// 3. Update the Text Blocks
	if (Txt_BottleProgress)
	{
		Txt_BottleProgress->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), PlacedBottles, TotalBottleCapacity)));
	}
	if (Txt_ShelfProgress)
	{
		Txt_ShelfProgress->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CompletedShelves, TotalShelves)));
	}
}

void UWCOMasterUI::ClearOverlay()
{
	if (ActiveViewOverlay)
	{
		ActiveViewOverlay->ClearChildren();
	}
}

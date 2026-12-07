// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOMasterUI.generated.h"

class UCircularThrobber;
class UWCOPauseMenuWidget;
class UTextBlock;
class UScrollBox;
class UCanvasPanel;
class UOverlay;
class UWCOInventoryItemWidget;
class AWCOBottleBase;
class UWCOSettingsMenuWidget;

UCLASS()
class WINECELLAR_API UWCOMasterUI : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// The ONLY Canvas Panel in the entire project
	UPROPERTY(meta = (BindWidget))
	UCanvasPanel* RootCanvas;

	// The container where we will inject the Main Menu, Inventory, or Save Menu
	UPROPERTY(meta = (BindWidget))
	UOverlay* ActiveViewOverlay;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_BottleProgress;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_ShelfProgress;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_TotalXP;

	UPROPERTY(meta = (BindWidgetOptional))
	UScrollBox* Scroll_InventoryList;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_CarryCapacity;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_InteractKey;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_JumpKey;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_SkillMenuKey;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_CrouchKey;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UCanvasPanel* GameplayContainer;
	
	// --- Settings Menu ---
	UPROPERTY(meta = (BindWidgetOptional))
	UWCOSettingsMenuWidget* SettingsMenuWidget;
	
	// --- AutoSave ---
	UPROPERTY(meta = (BindWidgetOptional))
	UOverlay* AutosaveOverlay; 

	UPROPERTY(meta = (BindWidgetOptional))
	UCircularThrobber* AutosaveThrobber;

	void OpenSettingsMenu();
	void ShowAutosaveIndicator();

	// Helper function to push small WBPs into the overlay
	UFUNCTION(BlueprintCallable, Category = "UI")
	void PushWidgetToOverlay(UUserWidget* NewWidget);
	
	// Swaps the keybind text between Keyboard and Gamepad
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateInputPrompts(bool bIsGamepad);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClearOverlay();
	
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateInventoryDisplay(int32 CurrentHeld, int32 MaxCapacity, const TArray<AWCOBottleBase*>& HeldItems);
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOInventoryItemWidget> InventoryItemClass;

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ToggleGameplayElements(bool bShow);
	
	UPROPERTY(meta = (BindWidgetOptional))
	UWCOPauseMenuWidget* PauseMenuWidget;

	// Flips the game state between Paused/Playing
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void TogglePauseMenu();
	
	// Sweeps the level and updates XP, Bottles, and Shelves
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void RefreshProgressText();
	
protected:
	
	virtual void NativeConstruct() override;

private:
	
	// Listener for the WCOSkillComponent delegate
	UFUNCTION()
	void UpdateXPDisplay(int32 NewTotalXP);
	
	FTimerHandle AutosaveUITimerHandle;
	void HideAutosaveIndicator();
};

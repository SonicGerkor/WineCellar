// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSaveMenuWidget.generated.h"

class UWCOButtonWidget;
class UWCOSavePromptWidget;
class UWCOSaveSlotWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSaveMenuClosedSignature);

UCLASS()
class WINECELLAR_API UWCOSaveMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	
	void InitializeMenu(bool bInLoadMode);
	
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnSaveMenuClosedSignature OnMenuClosed;

protected:
	
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UWCOSaveSlotWidget* Slot_1;

	UPROPERTY(meta = (BindWidget))
	UWCOSaveSlotWidget* Slot_2;

	UPROPERTY(meta = (BindWidget))
	UWCOSaveSlotWidget* Slot_3;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Back;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOSavePromptWidget> SavePromptClass;

private:
	
	// The function that listens to the slots
	UFUNCTION() 
	void OnAnySlotClicked(int32 ClickedSlotIndex);
	
	// The new listener for deletions
	UFUNCTION()
	void OnAnySlotDeleted(int32 ClickedSlotIndex);
	
	UFUNCTION() 
	void OnBackClicked();
	
	bool bIsLoadMode = false;
};

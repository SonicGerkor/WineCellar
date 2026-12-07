// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSavePromptWidget.generated.h"

class UBorder;
class UEditableTextBox;
class UWCOButtonWidget;
class UComboBoxString;

UCLASS()
class WINECELLAR_API UWCOSavePromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// Pass the slot index from the Save Menu when creating this prompt
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void SetupPrompt(int32 InSlotIndex);

protected:
	
	virtual void NativeConstruct() override;

	// The text box where the player types their name
	UPROPERTY(meta = (BindWidget))
	UEditableTextBox* Input_SaveName;
	
	UPROPERTY(meta = (BindWidget))
	UBorder* Border_SaveName;
	
	UPROPERTY(meta = (BindWidget))
	UComboBoxString* Dropdown_GameMode;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Confirm;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Cancel;

private:
	
	int32 TargetSlotIndex = -1;

	UFUNCTION()
	void OnSaveNameTextChanged(const FText& Text);
	
	UFUNCTION() 
	void OnConfirmClicked();
	
	UFUNCTION()
	void OnCancelClicked();
};

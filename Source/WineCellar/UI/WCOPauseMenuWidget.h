// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOPauseMenuWidget.generated.h"

class UWCOButtonWidget;
class UWCOMasterUI;

UCLASS()
class WINECELLAR_API UWCOPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Resume;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Save;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Settings;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_MainMenu;

	// Keep a reference to the parent Master UI so we can tell it to close us
	UPROPERTY()
	UWCOMasterUI* ParentMasterUI;

protected:
	
	virtual void NativeConstruct() override;

private:
	
	UFUNCTION() 
	void OnResumeClicked();
	
	UFUNCTION()
	void OnSaveClicked();
	
	UFUNCTION() 
	void OnSettingsClicked();
	
	UFUNCTION()
	void OnMainMenuClicked();
};

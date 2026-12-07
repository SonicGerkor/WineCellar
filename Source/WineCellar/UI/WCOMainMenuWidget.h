// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOMainMenuWidget.generated.h"

class UWCOButtonWidget;
class UWCOSaveMenuWidget;
class UWCOSettingsMenuWidget;
class UWCOCreditsMenuWidget;

UCLASS()
class WINECELLAR_API UWCOMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshSaveButtons();
	
protected:
	
	virtual void NativeConstruct() override;
	
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Continue;
	
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_NewGame;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_LoadGame;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Settings;
	
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Credits;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Quit;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOSaveMenuWidget> SaveMenuClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOSettingsMenuWidget> SettingsMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOCreditsMenuWidget> CreditsMenuClass;

private:
	
	UFUNCTION() 
	void OnNewGameClicked();
	
	UFUNCTION() 
	void OnContinueClicked();
	
	UFUNCTION() 
	void OnLoadGameClicked();
	
	UFUNCTION() 
	void OnSettingsClicked();
	
	UFUNCTION() 
	void OnCreditsClicked();
	
	UFUNCTION() 
	void OnQuitClicked();
};

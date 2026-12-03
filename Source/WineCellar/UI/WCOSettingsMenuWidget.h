// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSettingsMenuWidget.generated.h"

class UWCOMasterUI;
class UComboBoxString;
class USlider;
class UWCOButtonWidget;

UCLASS()
class WINECELLAR_API UWCOSettingsMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UPROPERTY()
	UWCOMasterUI* ParentMasterUI;
	
protected:
	
	virtual void NativeConstruct() override;
	
	virtual FReply NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	
	// --- Audio Controls ---
	// You can swap these to UWCOSliderWidget pointers later when you build your custom class
	UPROPERTY(meta = (BindWidget))
	USlider* Slider_Music;

	UPROPERTY(meta = (BindWidget))
	USlider* Slider_FX;

	// --- Graphics Controls ---
	UPROPERTY(meta = (BindWidget))
	UComboBoxString* Combo_Resolution;

	UPROPERTY(meta = (BindWidget))
	UComboBoxString* Combo_AntiAliasing;

	UPROPERTY(meta = (BindWidget))
	UComboBoxString* Combo_Shadows;

	UPROPERTY(meta = (BindWidget))
	UComboBoxString* Combo_Textures;

	// --- Buttons ---
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Apply;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Back;
	
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	USoundSubmix* MasterMusicSubmix;

	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	USoundSubmix* MasterFXSubmix;

private:
	
	UFUNCTION()
	void OnApplyClicked();
		
	UFUNCTION() 
	void OnBackClicked();
	
	UFUNCTION() 
	void OnMusicSliderChanged(const float Value);
	
	UFUNCTION() 
	void OnFXSliderChanged(const float Value);
	
	// Helper function to populate the Low/Medium/High/Epic dropdowns
	void PopulateQualityDropdown(UComboBoxString* TargetComboBox);
};

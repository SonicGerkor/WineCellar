// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSettingsMenuWidget.h"
#include "WCOButtonWidget.h"
#include "Components/ComboBoxString.h"
#include "GameFramework/GameUserSettings.h"

void UWCOSettingsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Bind button clicks
	if (Btn_Apply) Btn_Apply->OnClicked.AddDynamic(this, &UWCOSettingsMenuWidget::OnApplyClicked);
	if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UWCOSettingsMenuWidget::OnBackClicked);

	// Populate the Standard Quality Dropdowns (0: Low, 1: Medium, 2: High, 3: Epic)
	PopulateQualityDropdown(Combo_AntiAliasing);
	PopulateQualityDropdown(Combo_Shadows);
	PopulateQualityDropdown(Combo_Textures);

	// Populate Resolution Dropdown dynamically based on the player's monitor
	if (Combo_Resolution)
	{
		Combo_Resolution->ClearOptions();
		
		// Optional: You can hardcode standard 16:9 resolutions for a cleaner list
		Combo_Resolution->AddOption(TEXT("1920x1080"));
		Combo_Resolution->AddOption(TEXT("2560x1440"));
		Combo_Resolution->AddOption(TEXT("3840x2160"));
		
		Combo_Resolution->SetSelectedIndex(0); // Default to 1080p for now
	}

	// (Audio Sliders don't need population, just set their default values in the Editor from 0.0 to 1.0)
}

void UWCOSettingsMenuWidget::PopulateQualityDropdown(UComboBoxString* TargetComboBox)
{
	if (TargetComboBox)
	{
		TargetComboBox->ClearOptions();
		TargetComboBox->AddOption(TEXT("Low"));
		TargetComboBox->AddOption(TEXT("Medium"));
		TargetComboBox->AddOption(TEXT("High"));
		TargetComboBox->AddOption(TEXT("Epic"));
		TargetComboBox->SetSelectedIndex(2);
	}
}

void UWCOSettingsMenuWidget::OnApplyClicked()
{
	// Fetch the engine's master settings object
	if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
	{
		// 1. Apply Anti-Aliasing
		if (Combo_AntiAliasing)
			UserSettings->SetAntiAliasingQuality(Combo_AntiAliasing->GetSelectedIndex());

		// 2. Apply Shadows
		if (Combo_Shadows)
			UserSettings->SetShadowQuality(Combo_Shadows->GetSelectedIndex());

		// 3. Apply Textures
		if (Combo_Textures)
			UserSettings->SetTextureQuality(Combo_Textures->GetSelectedIndex());

		// 4. Apply Resolution (Parse the string "1920x1080" into an FIntPoint)
		if (Combo_Resolution)
		{
			const FString SelectedRes = Combo_Resolution->GetSelectedOption();
			FString LeftString, RightString;
			if (SelectedRes.Split(TEXT("x"), &LeftString, &RightString))
			{
				const FIntPoint NewRes(FCString::Atoi(*LeftString), FCString::Atoi(*RightString));
				UserSettings->SetScreenResolution(NewRes);
			}
		}

		// Save to the player's local AppData folder and force the engine to update immediately
		UserSettings->ApplySettings(false);
	}
	
	// Audio Slider implementation will go here once you set up your WCOSoundManager
}

void UWCOSettingsMenuWidget::OnBackClicked()
{
	RemoveFromParent();
}

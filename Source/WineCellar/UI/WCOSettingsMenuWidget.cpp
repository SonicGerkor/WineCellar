// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSettingsMenuWidget.h"
#include "WCOButtonWidget.h"
#include "WCOMasterUI.h"
#include "WCOPauseMenuWidget.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "GameFramework/GameUserSettings.h"
#include "WineCellar/Audio/WCOAudioSubsystem.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"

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

	if (UWCOAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UWCOAudioSubsystem>())
	{
		AudioSub->InitializeSubmixes(MasterMusicSubmix, MasterFXSubmix);

		if (Slider_Music)
		{
			Slider_Music->SetValue(AudioSub->GetMusicVolume());
			Slider_Music->OnValueChanged.AddDynamic(this, &UWCOSettingsMenuWidget::OnMusicSliderChanged);
		}

		if (Slider_FX)
		{
			Slider_FX->SetValue(AudioSub->GetFXVolume());
			Slider_FX->OnValueChanged.AddDynamic(this, &UWCOSettingsMenuWidget::OnFXSliderChanged);
		}
	}
}

FReply UWCOSettingsMenuWidget::NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// Check for Gamepad 'B' / Circle, or PC Escape key
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right || InKeyEvent.GetKey() == EKeys::Escape)
	{
		// Trigger the exact same logic as clicking the Back button
		OnBackClicked();
		
		// Consume the input so it doesn't bleed through to the game world
		return FReply::Handled();
	}

	// If it was any other key, let the engine handle it normally
	return Super::NativeOnKeyDown(MyGeometry, InKeyEvent);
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
	
	if (const UWCOAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UWCOAudioSubsystem>())
	{
		if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
		{
			if (GI->CurrentSaveData)
			{
				// Copy the live volumes from the subsystem into the save object
				GI->CurrentSaveData->MasterMusicVolume = AudioSub->GetMusicVolume();
				GI->CurrentSaveData->MasterFXVolume = AudioSub->GetFXVolume();

				// Tell the Game Instance to write the updated object to the hard drive
				GI->SaveGame();
			}
		}
	}
}

void UWCOSettingsMenuWidget::OnMusicSliderChanged(const float Value)
{
	if (UWCOAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UWCOAudioSubsystem>())
	{
		AudioSub->SetMusicVolume(Value);
	}
}

void UWCOSettingsMenuWidget::OnFXSliderChanged(const float Value)
{
	if (UWCOAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UWCOAudioSubsystem>())
	{
		AudioSub->SetFXVolume(Value);
	}
}

void UWCOSettingsMenuWidget::OnBackClicked()
{
	if (ParentMasterUI)
	{
		// We are in-game! Hide this widget and show the Pause Menu again.
		SetVisibility(ESlateVisibility::Collapsed);
		
		if (ParentMasterUI->PauseMenuWidget)
		{
			ParentMasterUI->PauseMenuWidget->SetVisibility(ESlateVisibility::Visible);
			
			// Give focus back to the pause menu for gamepad users
			if (APlayerController* PC = GetOwningPlayer())
			{
				FInputModeGameAndUI InputMode;
				InputMode.SetWidgetToFocus(ParentMasterUI->PauseMenuWidget->TakeWidget());
				PC->SetInputMode(InputMode);
			}
		}
	}
	else
	{
		// We are in the Main Menu! Just destroy it.
		RemoveFromParent();
	}
}

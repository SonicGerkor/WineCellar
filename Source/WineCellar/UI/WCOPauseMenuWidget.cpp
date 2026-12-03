// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOPauseMenuWidget.h"
#include "WCOButtonWidget.h"
#include "WCOMasterUI.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Game/WCOGameInstance.h"

void UWCOPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Resume) Btn_Resume->OnClicked.AddDynamic(this, &UWCOPauseMenuWidget::OnResumeClicked);
	if (Btn_Save) Btn_Save->OnClicked.AddDynamic(this, &UWCOPauseMenuWidget::OnSaveClicked);
	if (Btn_Settings) Btn_Settings->OnClicked.AddDynamic(this, &UWCOPauseMenuWidget::OnSettingsClicked);
	if (Btn_MainMenu) Btn_MainMenu->OnClicked.AddDynamic(this, &UWCOPauseMenuWidget::OnMainMenuClicked);
}

void UWCOPauseMenuWidget::OnResumeClicked()
{
	// Route the resume command back to the Master UI to handle unpausing cleanly
	if (ParentMasterUI)
	{
		ParentMasterUI->TogglePauseMenu();
	}
}

void UWCOPauseMenuWidget::OnSaveClicked()
{
	// 1. Trigger the Autosave
	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		GI->AutosaveGame();
	}

	// 2. Unpause and travel to the Main Menu
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName("MainMenuMap"));
}

void UWCOPauseMenuWidget::OnSettingsClicked()
{
	if (ParentMasterUI)
	{
		ParentMasterUI->OpenSettingsMenu();
	}
}

void UWCOPauseMenuWidget::OnMainMenuClicked()
{
	// Unpause before traveling, otherwise the next map might load frozen!
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName("MainMenuMap"));
}

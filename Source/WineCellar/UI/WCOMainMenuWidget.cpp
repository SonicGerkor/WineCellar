// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOMainMenuWidget.h"

#include "WCOButtonWidget.h"
#include "WCOCreditsMenuWidget.h"
#include "WCOSettingsMenuWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/SaveGame/WCOSaveMenuWidget.h"

void UWCOMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Default to New Game
	const UWidget* StartingButton = Btn_NewGame;

	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		if (GI->GetContinueSlotIndex() != -1 && Btn_Continue)
		{
			StartingButton = Btn_Continue;
		}
	}
	
	if (APlayerController* PC = GetOwningPlayer())
	{
		// 2. Create the UI-Only configuration
		FInputModeUIOnly InputModeData;
        
		// 3. Force the engine to keep focus on THIS specific widget
		InputModeData.SetWidgetToFocus(TakeWidget());
        
		// 4. Prevent the mouse from being trapped inside the game window borders
		InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

		// 5. Apply the settings and ensure the cursor is visible
		PC->SetInputMode(InputModeData);
		PC->bShowMouseCursor = true;
	}

	if (Btn_NewGame) Btn_NewGame->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnNewGameClicked);
	if (Btn_Continue) Btn_Continue->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnContinueClicked);
	if (Btn_LoadGame) Btn_LoadGame->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnLoadGameClicked);
	if (Btn_Settings) Btn_Settings->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnSettingsClicked);
	if (Btn_Credits) Btn_Credits->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnCreditsClicked);
	if (Btn_Quit) Btn_Quit->OnClicked.AddDynamic(this, &UWCOMainMenuWidget::OnQuitClicked);
	
	if (Btn_Continue)
	{
		if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
		{
			if (GI->GetContinueSlotIndex() == -1)
			{
				Btn_Continue->SetVisibility(ESlateVisibility::Collapsed);
				UE_LOG(LogTemp, Warning, TEXT("COLLAPSED"));
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Visible"));
				Btn_Continue->SetVisibility(ESlateVisibility::Visible);
			}
		}
	}
}

void UWCOMainMenuWidget::OnNewGameClicked()
{
	if (SaveMenuClass)
	{
		if (UWCOSaveMenuWidget* SaveMenu = CreateWidget<UWCOSaveMenuWidget>(GetWorld(), SaveMenuClass))
		{
			// Add to viewport with a higher Z-Order so it draws on top of the main menu
			SaveMenu->AddToViewport(10); 
			
			// Optional: Route gamepad focus to the Save Menu's Back button here
			if (APlayerController* PC = GetOwningPlayer())
			{
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(SaveMenu->TakeWidget());
				PC->SetInputMode(InputMode);
			}
		}
	}
}

void UWCOMainMenuWidget::OnContinueClicked()
{
	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		GI->ContinueLatestGame();
	}
}

void UWCOMainMenuWidget::OnLoadGameClicked()
{
	if (SaveMenuClass)
	{
		if (UWCOSaveMenuWidget* SaveMenu = CreateWidget<UWCOSaveMenuWidget>(GetWorld(), SaveMenuClass))
		{
			SaveMenu->AddToViewport(10); 
			
			// Optional Gamepad Routing
			if (APlayerController* PC = GetOwningPlayer())
			{
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(SaveMenu->TakeWidget());
				PC->SetInputMode(InputMode);
			}
		}
	}
}

void UWCOMainMenuWidget::OnSettingsClicked()
{
	if (SettingsMenuClass)
	{
		// Update the cast to your custom class
		if (UWCOSettingsMenuWidget* SettingsMenu = CreateWidget<UWCOSettingsMenuWidget>(GetWorld(), SettingsMenuClass))
		{
			SettingsMenu->AddToViewport(10); 
		}
	}
}

void UWCOMainMenuWidget::OnCreditsClicked()
{
	if (CreditsMenuClass)
	{
		// Update the cast to your custom class
		if (UWCOCreditsMenuWidget* CreditsMenu = CreateWidget<UWCOCreditsMenuWidget>(GetWorld(), CreditsMenuClass))
		{
			CreditsMenu->AddToViewport(10); 
		}
	}
}

void UWCOMainMenuWidget::OnQuitClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, true);
	}
}
// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "WineCellar/UI/WCOHUD.h"
#include "WineCellar/UI/WCOMasterUI.h"
#include "WineCellar/UI/WCOSkillMenuWidget.h"

void AWCOPlayerController::BeginPlay()
{
	Super::BeginPlay();

	const FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;
}

bool AWCOPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	if (Params.Event == IE_Pressed)
	{
		if (Params.Key == EKeys::Escape || Params.Key == EKeys::Gamepad_Special_Right)
		{
			if (const AWCOHUD* PC_HUD = GetHUD<AWCOHUD>())
			{
				if (PC_HUD->MasterUIInstance)
				{
					PC_HUD->MasterUIInstance->TogglePauseMenu();
					return true;
				}
			}
		}
	}
	
	if (Params.Key.IsAxis1D() && FMath::Abs(Params.AmountDepressed) < 0.2f)
	{
		return Super::InputKey(Params);
	}

	// Safely check if the physical key belongs to a gamepad
	const bool bIsGamepadKey = Params.Key.IsGamepadKey();
	
	// If the device changed since the last frame
	if (bIsGamepadKey != bIsUsingGamepad)
	{
		bIsUsingGamepad = bIsGamepadKey;
		
		// Tell the Master UI to swap the prompt text!
		if (const AWCOHUD* PC_HUD = GetHUD<AWCOHUD>())
		{
			if (PC_HUD->MasterUIInstance)
			{
				PC_HUD->MasterUIInstance->UpdateInputPrompts(bIsUsingGamepad);
			}
		}
	}
	
	return Super::InputKey(Params);
}

void AWCOPlayerController::ToggleSkillMenu()
{
	// SCENARIO A: Menu is open -> Close it and return to the game
	if (ActiveSkillMenu && ActiveSkillMenu->IsInViewport())
	{
		ActiveSkillMenu->RemoveFromParent();
		ActiveSkillMenu = nullptr;

		const FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		bShowMouseCursor = false;
	}
	else 
	{
		if (SkillMenuClass)
		{
			ActiveSkillMenu = CreateWidget<UWCOSkillMenuWidget>(this, SkillMenuClass);
			if (ActiveSkillMenu)
			{
				ActiveSkillMenu->AddToViewport();

				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(ActiveSkillMenu->TakeWidget());
				SetInputMode(InputMode);
				bShowMouseCursor = true;
			}
		}
	}
}

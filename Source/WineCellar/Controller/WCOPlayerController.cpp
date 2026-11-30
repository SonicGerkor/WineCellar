// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "WineCellar/UI/WCOSkillMenuWidget.h"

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

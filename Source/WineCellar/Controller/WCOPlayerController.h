// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WCOPlayerController.generated.h"

class UWCOSkillMenuWidget;

UCLASS()
class WINECELLAR_API AWCOPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	
	// Public so the Character can trigger it
	void ToggleSkillMenu();

protected:
	
	virtual void BeginPlay() override;
	
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	// The class we assign in the Blueprint editor (WBP_SkillMenu)
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWCOSkillMenuWidget> SkillMenuClass;

private:

	// A pointer to the active menu so we can destroy it when 'T' is pressed again
	UPROPERTY()
	UWCOSkillMenuWidget* ActiveSkillMenu;
	
	bool bIsUsingGamepad = false;
};

// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOHUD.h"
#include "WCOMasterUI.h"

void AWCOHUD::BeginPlay()
{
	Super::BeginPlay();

	if (MasterUIClass)
	{
		MasterUIInstance = CreateWidget<UWCOMasterUI>(GetWorld(), MasterUIClass);
		if (MasterUIInstance)
		{
			MasterUIInstance->ToggleGameplayElements(bIsGameplayHUD);
			MasterUIInstance->AddToViewport();
		}
	}
}

void AWCOHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MasterUIInstance)
	{
		// Force the widget to detach from the viewport/world
		MasterUIInstance->RemoveFromParent();
		
		// Clear the pointer so it can be garbage collected
		MasterUIInstance = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOCreditsMenuWidget.h"
#include "WCOButtonWidget.h"

void UWCOCreditsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UWCOCreditsMenuWidget::OnBackClicked);
}

void UWCOCreditsMenuWidget::OnBackClicked()
{
	RemoveFromParent();
}

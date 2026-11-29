// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOButtonWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UWCOButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (TitleText)
	{
		TitleText->SetText(ButtonText);
	}
}

void UWCOButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (MainButton)
	{
		MainButton->OnClicked.AddDynamic(this, &UWCOButtonWidget::HandleButtonClicked);
	}
}

void UWCOButtonWidget::HandleButtonClicked()
{
	OnClicked.Broadcast();
}
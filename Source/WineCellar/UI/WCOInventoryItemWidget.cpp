// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOInventoryItemWidget.h"
#include "Components/TextBlock.h"

void UWCOInventoryItemWidget::SetBottleName(const FString& InName)
{
	if (Txt_BottleName)
	{
		Txt_BottleName->SetText(FText::FromString(InName));
	}
}

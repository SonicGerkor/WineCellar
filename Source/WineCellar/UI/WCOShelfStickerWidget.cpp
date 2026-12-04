// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOShelfStickerWidget.h"
#include "Components/TextBlock.h"

void UWCOShelfStickerWidget::UpdateStickerData(const FString& InCategoryName, const int32 CurrentCount, const int32 TargetCount)
{
	if (Txt_CategoryName)
	{
		Txt_CategoryName->SetText(FText::FromString(InCategoryName));
	}

	if (Txt_Progress)
	{
		const FString ProgressStr = FString::Printf(TEXT("%d / %d"), CurrentCount, TargetCount);
		Txt_Progress->SetText(FText::FromString(ProgressStr));
	}
}

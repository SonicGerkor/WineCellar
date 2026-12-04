// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOShelfStickerWidget.generated.h"

class UTextBlock;
class UImage;

UCLASS()
class WINECELLAR_API UWCOShelfStickerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_CategoryName;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_Progress;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Img_CategoryIcon;

	UFUNCTION(BlueprintCallable, Category = "Shelf Sticker")
	void UpdateStickerData(const FString& InCategoryName, const int32 CurrentCount, const int32 TargetCount);
};

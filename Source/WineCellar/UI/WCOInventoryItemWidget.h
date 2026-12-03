// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOInventoryItemWidget.generated.h"

class UTextBlock;

UCLASS()
class WINECELLAR_API UWCOInventoryItemWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// The only text element we need
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_BottleName;

	// Call this after spawning the widget to set the text
	UFUNCTION(BlueprintCallable, Category = "Inventory UI")
	void SetBottleName(const FString& InName);
};

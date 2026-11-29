// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOCreditsMenuWidget.generated.h"

class UWCOButtonWidget;

UCLASS()
class WINECELLAR_API UWCOCreditsMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Back;

private:
	
	UFUNCTION() 
	void OnBackClicked();
};

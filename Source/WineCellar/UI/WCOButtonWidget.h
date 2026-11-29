// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOButtonWidget.generated.h"

class UButton;
class UTextBlock;

// This gives us the green "+ On Clicked" node in the editor for our custom button
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWCOButtonClickedSignature);

UCLASS()
class WINECELLAR_API UWCOButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// The text that will appear on this specific button instance
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Settings")
	FText ButtonText;

	// The event we broadcast when the internal UButton is clicked
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnWCOButtonClickedSignature OnClicked;

protected:
	
	// Runs in the editor viewport so we can see the text update instantly
	virtual void NativePreConstruct() override;
	
	// Runs at runtime to bind the click
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UButton* MainButton;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* TitleText;

private:
	
	UFUNCTION()
	void HandleButtonClicked();
};

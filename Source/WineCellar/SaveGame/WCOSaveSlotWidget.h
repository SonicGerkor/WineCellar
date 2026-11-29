// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSaveSlotWidget.generated.h"

class UTextBlock;
class UButton;

// A custom delegate to broadcast when this specific slot is clicked
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlotClickedSignature, int32, SlotIndex);

UCLASS()
class WINECELLAR_API UWCOSaveSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// Which slot does this represent? (1, 2, or 3)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save Data")
	int32 AssignedSlotIndex;

	// The event the parent menu will listen to
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnSlotClickedSignature OnSlotClicked;

	// Call this from the parent menu to populate the text
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetupSlot(int32 InSlotIndex, bool bIsPopulated, const FString& SaveName = TEXT(""), int32 SommelierRank = 0);

protected:
	
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Slot;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_SaveName;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_RankInfo;

private:
	
	UFUNCTION()
	void HandleSlotClicked();
};

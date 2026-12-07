// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSaveSlotWidget.generated.h"

class USizeBox;
class UOverlay;
class UTextBlock;
class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlotClickedSignature, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlotDeletedSignature, int32, SlotIndex);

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
	
	// The event the parent menu will listen to for deletion
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnSlotDeletedSignature OnSlotDeleted;

	// Call this from the parent menu to populate the text
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetupSlot(int32 InSlotIndex, bool bIsPopulated, bool bIsLoadMode, const FString& SaveName = TEXT(""), int32 SommelierRank = 0, const FString& GameMode = TEXT(""));

protected:
	
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Slot;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_SaveName;
	
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_GameMode;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_RankInfo;
	
	UPROPERTY(meta = (BindWidget))
	UOverlay* Overlay_Delete;
	
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Delete;
	
	UPROPERTY(meta = (BindWidgetOptional))
	USizeBox* SizeBox_Delete;

private:
	
	UFUNCTION()
	void HandleSlotClicked();
	
	UFUNCTION()
	void HandleDeleteClicked();
};

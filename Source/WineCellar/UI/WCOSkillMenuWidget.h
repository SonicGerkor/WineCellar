// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WCOSkillMenuWidget.generated.h"

class UWCOButtonWidget;
class UWCOSkillButtonWidget;
class UWrapBox;
class UTextBlock;
class UDataTable;

UCLASS()
class WINECELLAR_API UWCOSkillMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

	// The template for the items we spawn into the grid
	UPROPERTY(EditDefaultsOnly, Category = "Skills")
	TSubclassOf<UWCOSkillButtonWidget> SkillButtonClass;

	UPROPERTY(EditDefaultsOnly, Category = "Skills")
	UDataTable* SkillDatabase;

	// --- Layout Containers ---
	UPROPERTY(meta = (BindWidget))
	UWrapBox* SkillGrid;

	// --- Info Panel ---
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_DetailName;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_DetailDesc;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_UpgradeCost;

	// --- Master Buttons ---
	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Upgrade;

	UPROPERTY(meta = (BindWidget))
	UWCOButtonWidget* Btn_Back;

private:
	
	FName CurrentlySelectedRow;
	
	void PopulateGrid();
	
	UFUNCTION() 
	void OnSkillSelected(FName SelectedRowName);
	
	UFUNCTION() 
	void OnUpgradeClicked();
	
	UFUNCTION() 
	void OnBackClicked();
};

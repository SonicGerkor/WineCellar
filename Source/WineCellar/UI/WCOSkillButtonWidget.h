// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WineCellar/Character/WCOSkillTypes.h"
#include "WCOSkillButtonWidget.generated.h"

class UTextBlock;
class UImage;
class UButton;

// Custom delegate to tell the main menu which skill was clicked
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillButtonClickedSignature, FName, SkillRowName);

UCLASS()
class WINECELLAR_API UWCOSkillButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	
	// Injects the data table info into the visual elements
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void InitializeSkillButton(FName InRowName, const FSkillData& SkillData, int32 CurrentLevel);

	// Toggles the gold highlight outline when clicked
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void SetSelectedState(const bool bIsSelected);
	
	// Updates just the level text after an upgrade
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void RefreshLevelDisplay(const int32 NewLevel, const int32 MaxLevel);

	FOnSkillButtonClickedSignature OnSkillButtonClicked;
	FName AssignedRowName;

protected:
	
	virtual void NativeConstruct() override;
	
	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Hitbox;

	UPROPERTY(meta = (BindWidget))
	UImage* Img_SkillIcon;

	UPROPERTY(meta = (BindWidget))
	UImage* Img_SelectionHighlight;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_SkillName;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_Level;

private:
	
	UFUNCTION() 
	void OnInternalButtonClicked();
};

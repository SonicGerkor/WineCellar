// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WineCellar/Character/WCOSkillTypes.h"
#include "WCOSkillComponent.generated.h"

class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnXPChangedSignature, int32, NewTotalXP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillLeveledUpSignature, FName, SkillName, int32, NewLevel);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WINECELLAR_API UWCOSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	
	UWCOSkillComponent();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Progression")
	int32 CurrentXP;

	UPROPERTY(BlueprintAssignable, Category = "Progression")
	FOnXPChangedSignature OnXPChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Progression")
	FOnSkillLeveledUpSignature OnSkillLeveledUp;

	// The actual CSV Data Table asset assigned in the Blueprint Editor
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skills")
	UDataTable* SkillDatabase;
	
	// Tracks the current level of unlocked skills (Key: RowName, Value: Current Level)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skills")
	TMap<FName, int32> UnlockedSkills;
	
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void AddXP(int32 AmountToAdd);

	// Called by your WBP_SkillButton when clicked
	UFUNCTION(BlueprintCallable, Category = "Progression")
	bool TryPurchaseSkill(FName SkillRowName, int32 Cost);
	
	// Helper function for the UI and Game Modes to check a skill's power
	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetSkillLevel(FName SkillRowName) const;

	// Universal fetch function for the rest of your game to use
	UFUNCTION(BlueprintCallable, Category = "Skills")
	float GetModifierValue(const ESkillModifierType ModType) const;
};
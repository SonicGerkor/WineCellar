// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSkillComponent.h"

UWCOSkillComponent::UWCOSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	CurrentXP = 0;
}

void UWCOSkillComponent::AddXP(int32 AmountToAdd)
{
	// Check if the player has the TerroirIntuition (XP Multiplier) skill!
	if (UnlockedSkills.Contains(TEXT("TerroirIntuition")))
	{
		const int32 SkillLevel = UnlockedSkills[TEXT("TerroirIntuition")];
		const float Multiplier = 1.0f + (0.1f * SkillLevel); // e.g., Level 1 = +10% XP, Level 2 = +20%
		AmountToAdd = FMath::RoundToInt(static_cast<float>(AmountToAdd) * Multiplier);
	}

	CurrentXP += AmountToAdd;
	
	// Tell the HUD to update the XP bar
	OnXPChanged.Broadcast(CurrentXP);
    
	UE_LOG(LogTemp, Log, TEXT("Gained %d XP. Total XP: %d"), AmountToAdd, CurrentXP);
}

bool UWCOSkillComponent::TryPurchaseSkill(FName SkillRowName, int32 Cost)
{
	if (CurrentXP >= Cost)
	{
		// 1. Deduct the XP and update the HUD
		CurrentXP -= Cost;
		OnXPChanged.Broadcast(CurrentXP);

		// 2. Increment the skill level
		int32 NewLevel = 1;
		if (UnlockedSkills.Contains(SkillRowName))
		{
			NewLevel = UnlockedSkills[SkillRowName] + 1;
		}
		
		UnlockedSkills.Add(SkillRowName, NewLevel);
		
		// 3. Tell the Skill Menu UI to update its buttons
		OnSkillLeveledUp.Broadcast(SkillRowName, NewLevel);

		UE_LOG(LogTemp, Warning, TEXT("Purchased %s! Now Level %d."), *SkillRowName.ToString(), NewLevel);
		return true; // Success (UI can play a 'Cha-Ching' sound)
	}

	UE_LOG(LogTemp, Warning, TEXT("Not enough XP. Need %d, have %d."), Cost, CurrentXP);
	return false; // Failure (UI can play a 'Denied' buzzer sound)
}

int32 UWCOSkillComponent::GetSkillLevel(FName SkillRowName) const
{
	if (const int32* FoundLevel = UnlockedSkills.Find(SkillRowName))
	{
		return *FoundLevel;
	}
	// If they don't have it, they are Level 0
	return 0;
}

float UWCOSkillComponent::GetModifierValue(const ESkillModifierType ModType) const
{
	float TotalModifier = 1.0f; // Default baseline is 100%

	if (!SkillDatabase)
	{
		UE_LOG(LogTemp, Error, TEXT("SkillComponent on %s has no SkillDatabase assigned!"), *GetOwner()->GetName());
		return TotalModifier;
	}

	for (const auto& SkillPair : UnlockedSkills)
	{
		// Look up the row in DT_SkillDatabase using the TMap Key
		if (const FSkillData* SkillData = SkillDatabase->FindRow<FSkillData>(SkillPair.Key, TEXT("SkillModifierLookup")))
		{
			if (SkillData->ModifierType == ModType)
			{
				// Add the cumulative boost based on the player's level in this skill
				TotalModifier += (SkillData->ValuePerLevel * SkillPair.Value);
			}
		}
	}
	
	return TotalModifier;
}

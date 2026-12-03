// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "WCOGameInstance.generated.h"

class UWCOSaveGame;

UCLASS()
class WINECELLAR_API UWCOGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	
	// Update Create to accept the Game Mode string
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void CreateNewGame(int32 SlotIndex, const FString& SaveName, const FString& GameMode);

	// A new master function to handle the actual map loading string
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void LoadAndPlayGame(const int32 SlotIndex);
	
	// The SaveGame object currently loaded into memory
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save System")
	UWCOSaveGame* CurrentSaveData;

	// The slot ID (1, 2, or 3) we are currently playing on
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save System")
	int32 CurrentSlotIndex = -1;

	// Loads a specific slot into memory (returns true if successful)
	UFUNCTION(BlueprintCallable, Category = "Save System")
	bool LoadGame(int32 SlotIndex);
	
	// Finds the most recent save file and loads it instantly
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void ContinueLatestGame();

	// Saves the active memory state back to the hard drive
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void SaveGame();

	// Checks slots 1, 2, and 3 to find the one with the newest LastSaveTime
	UFUNCTION(BlueprintCallable, Category = "Save System")
	int32 GetContinueSlotIndex();
	
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void AutosaveGame();

private:
	
	FString GetSlotName(int32 SlotIndex) const;
};

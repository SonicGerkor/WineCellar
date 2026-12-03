// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Character/WCOCharacter.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"

FString UWCOGameInstance::GetSlotName(int32 SlotIndex) const
{
	return FString::Printf(TEXT("CellarSlot_%d"), SlotIndex);
}

void UWCOGameInstance::CreateNewGame(int32 SlotIndex, const FString& SaveName, const FString& GameMode)
{
	// 1. Create a brand new, empty SaveGame object
	if (UWCOSaveGame* NewSave = Cast<UWCOSaveGame>(UGameplayStatics::CreateSaveGameObject(UWCOSaveGame::StaticClass())))
	{
		// 2. Set the initial defaults
		NewSave->SaveSlotName = SaveName;
		NewSave->LastSaveTime = FDateTime::Now();
		NewSave->SommelierRank = 1;
		NewSave->TotalMoney = 0.0f;
		
		// Don't forget to save the dropdown choice!
		NewSave->SelectedGameMode = GameMode;

		// 3. Save it to the hard drive
		UGameplayStatics::SaveGameToSlot(NewSave, GetSlotName(SlotIndex), 0);

		// 4. Set it as our active memory state
		CurrentSaveData = NewSave;
		CurrentSlotIndex = SlotIndex;
		
		LoadAndPlayGame(SlotIndex);
	}
}

void UWCOGameInstance::LoadAndPlayGame(const int32 SlotIndex)
{
	// 1. Ensure the data is loaded into memory
	LoadGame(SlotIndex); 

	if (CurrentSaveData)
	{
		// 2. FALLBACK: If this is an old save file with an empty string, default to Bottle
		FString ModeToLoad = CurrentSaveData->SelectedGameMode;
		if (ModeToLoad.IsEmpty())
		{
			ModeToLoad = TEXT("Bottle");
		}

		// 3. Format the options string using the safe variable
		const FString Options = FString::Printf(TEXT("?game=/Game/Blueprints/Game/BP_GameMode_%s.BP_GameMode_%s_C"), 
			*ModeToLoad, *ModeToLoad);

		// 4. Load the map with the forced Game Mode
		UGameplayStatics::OpenLevel(this, FName("CellarMap"), true, Options);
	}
}

bool UWCOGameInstance::LoadGame(int32 SlotIndex)
{
	const FString TargetSlot = GetSlotName(SlotIndex);

	// 1. Check if the file actually exists on the hard drive
	if (UGameplayStatics::DoesSaveGameExist(TargetSlot, 0))
	{
		// 2. Load it and cast it to our custom class
		if (UWCOSaveGame* LoadedSave = Cast<UWCOSaveGame>(UGameplayStatics::LoadGameFromSlot(TargetSlot, 0)))
		{
			CurrentSaveData = LoadedSave;
			CurrentSlotIndex = SlotIndex;
			return true;
		}
	}
	return false;
}

void UWCOGameInstance::ContinueLatestGame()
{
	int32 LatestSlot = -1;
	FDateTime LatestTime = FDateTime::MinValue();

	// 1. Loop through all 3 possible slots to find the newest one
	for (int32 i = 1; i <= 3; ++i)
	{
		FString SlotName = FString::Printf(TEXT("CellarSlot_%d"), i);
		
		if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
		{
			if (const UWCOSaveGame* SaveObj = Cast<UWCOSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
			{
				// If this save is newer than our current record, update the record
				if (SaveObj->LastSaveTime > LatestTime)
				{
					LatestTime = SaveObj->LastSaveTime;
					LatestSlot = i;
				}
			}
		}
	}

	// 2. If we found a valid save file, execute the load and map transition
	if (LatestSlot != -1)
	{
		// Reuse the function you already wrote!
		LoadAndPlayGame(LatestSlot);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("No save files found to continue."));
	}
}

void UWCOGameInstance::SaveGame()
{
	if (CurrentSaveData && CurrentSlotIndex != -1)
	{
		// 1. Update the timestamp so "Continue" always grabs the newest one
		CurrentSaveData->LastSaveTime = FDateTime::Now();

		// 2. Write the memory state to the hard drive
		UGameplayStatics::SaveGameToSlot(CurrentSaveData, GetSlotName(CurrentSlotIndex), 0);
	}
}

int32 UWCOGameInstance::GetContinueSlotIndex()
{
	int32 NewestSlot = -1;
	FDateTime NewestTime = FDateTime::MinValue();

	// Loop strictly through slots 1, 2, and 3
	for (int32 i = 1; i <= 3; i++)
	{
		FString TargetSlot = GetSlotName(i);

		if (UGameplayStatics::DoesSaveGameExist(TargetSlot, 0))
		{
			// Load just the header data to check the time
			if (const UWCOSaveGame* TempSave = Cast<UWCOSaveGame>(UGameplayStatics::LoadGameFromSlot(TargetSlot, 0)))
			{
				if (TempSave->LastSaveTime > NewestTime)
				{
					NewestTime = TempSave->LastSaveTime;
					NewestSlot = i;
				}
			}
		}
	}

	return NewestSlot; 
}

void UWCOGameInstance::AutosaveGame()
{
	if (CurrentSlotIndex == -1 || !CurrentSaveData) return;

	// 1. Gather Profile Data
	if (AWCOCharacter* PlayerChar = Cast<AWCOCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		// CurrentSaveData->SommelierRank = PlayerChar->GetRank();
		// CurrentSaveData->TotalMoney = PlayerChar->GetMoney();
	}

	// 2. Gather Cellar State (Loop over all shelves and record bottles)
	CurrentSaveData->SavedBottles.Empty();
	// TODO: Add your logic here to populate CurrentSaveData->SavedBottles[cite: 6]

	// 3. Update the timestamp for the "Continue" button[cite: 6]
	CurrentSaveData->LastSaveTime = FDateTime::Now();

	// 4. Write to disk using the exact same naming convention as your Save Menu[cite: 7]
	const FString SlotString = FString::Printf(TEXT("CellarSlot_%d"), CurrentSlotIndex);
	UGameplayStatics::SaveGameToSlot(CurrentSaveData, SlotString, 0);

	UE_LOG(LogTemp, Warning, TEXT("Autosaved to %s"), *SlotString);
}

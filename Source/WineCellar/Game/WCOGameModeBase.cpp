// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOGameModeBase.h"
#include "WCOGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"

AWCOGameModeBase::AWCOGameModeBase()
{
	// Default to no restrictions if this base class is accidentally used
	ActiveSortingMode = EWCOSortingMode::None;
}

void AWCOGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	// The moment ANY of the child maps finish loading, it automatically spawns the saved bottles
	LoadCellarState();
}

void AWCOGameModeBase::SaveCellarState()
{
	UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData) return;

	// 1. Clear the old array so we don't duplicate bottles
	GI->CurrentSaveData->SavedBottles.Empty();

	// 2. Find every single bottle currently in the level
	TArray<AActor*> FoundBottles;
	if (BottleClass)
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), BottleClass, FoundBottles);

		for (const AActor* Actor : FoundBottles)
		{
			// 3. Extract the math
			FSavedBottleData NewBottleData;
			NewBottleData.WorldTransform = Actor->GetActorTransform();
			
			// We will add the data-table extraction here when the Bottle is built
			
			GI->CurrentSaveData->SavedBottles.Add(NewBottleData);
		}
	}

	// 4. Write it to disk
	GI->SaveGame();
	UE_LOG(LogTemp, Warning, TEXT("Saved %d bottles to disk!"), FoundBottles.Num());
}

void AWCOGameModeBase::LoadCellarState()
{
	const UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData || !BottleClass) return;

	for (const FSavedBottleData& SavedBottle : GI->CurrentSaveData->SavedBottles)
	{
		// 1. Spawn the blank bottle at the exact location it was saved
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(BottleClass, SavedBottle.WorldTransform, SpawnParams);

		// We will inject the data-table info here when the Bottle is built
	}
	
	UE_LOG(LogTemp, Warning, TEXT("Loaded %d bottles into the cellar!"), GI->CurrentSaveData->SavedBottles.Num());
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOGameModeBase.h"
#include "WCOGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"

AWCOGameModeBase::AWCOGameModeBase()
{
	// Default to no restrictions if this base class is accidentally used
	ActiveSortingMode = EWCOSortingMode::None;
}

void AWCOGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	if (const UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		if (GI->CurrentSaveData)
		{
			const FString ModeStr = GI->CurrentSaveData->SelectedGameMode;
			
			if (ModeStr == TEXT("Grape")) ActiveSortingMode = EWCOSortingMode::PerGrape;
			else if (ModeStr == TEXT("Region")) ActiveSortingMode = EWCOSortingMode::PerRegion;
			else ActiveSortingMode = EWCOSortingMode::PerBottle;
		}
	}

	// 2. Load the physical bottles
	LoadCellarState();
	
	// 3. Start the autosave timer
	GetWorld()->GetTimerManager().SetTimer(AutosaveTimerHandle, this, &AWCOGameModeBase::TriggerAutosave, 600.0f, true);
}

void AWCOGameModeBase::TriggerAutosave()
{
	SaveCellarState();
}

void AWCOGameModeBase::SaveCellarState()
{
	UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData) return;

	GI->CurrentSaveData->SavedBottles.Empty();

	TArray<AActor*> FoundBottles;
	if (BottleClass)
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), BottleClass, FoundBottles);

		for (AActor* Actor : FoundBottles)
		{
			if (const AWCOBottleBase* Bottle = Cast<AWCOBottleBase>(Actor))
			{
				FSavedBottleData NewBottleData;
				
				// 1. Save its exact physical location in the cellar
				NewBottleData.WorldTransform = Bottle->GetActorTransform();
				
				// 2. Save its identity
				NewBottleData.WineRowName = Bottle->WineRowName;

				// 3. Save its parent shelf (if it is attached to one)
				if (const AActor* ParentActor = Bottle->GetAttachParentActor())
				{
					NewBottleData.ParentShelfName = ParentActor->GetFName();
				}
				
				GI->CurrentSaveData->SavedBottles.Add(NewBottleData);
			}
		}
	}

	GI->SaveGame();
	UE_LOG(LogTemp, Warning, TEXT("Saved %d bottles to disk!"), FoundBottles.Num());
}

void AWCOGameModeBase::LoadCellarState()
{
	const UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData || !BottleClass) return;

	for (const FSavedBottleData& SavedBottle : GI->CurrentSaveData->SavedBottles)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		// 1. Spawn the physical actor
		if (AWCOBottleBase* SpawnedBottle = GetWorld()->SpawnActor<AWCOBottleBase>(BottleClass, SavedBottle.WorldTransform, SpawnParams))
		{
			// 2. Restore its identity
			SpawnedBottle->WineRowName = SavedBottle.WineRowName;

			// 3. Rebuild its stats and label from the Data Table
			if (WineDatabaseTable && !SavedBottle.WineRowName.IsNone())
			{
				static const FString ContextString(TEXT("CellarLoad"));
				if (const FWineData* FoundData = WineDatabaseTable->FindRow<FWineData>(SavedBottle.WineRowName, ContextString))
				{
					SpawnedBottle->InitializeWine(*FoundData);
				}
			}

			// 4. Force the physics to turn off so it sits statically on the shelf
			SpawnedBottle->OnPlaced();
		}
	}
	
	UE_LOG(LogTemp, Warning, TEXT("Loaded %d bottles into the cellar!"), GI->CurrentSaveData->SavedBottles.Num());
}

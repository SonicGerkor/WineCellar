// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOGameModeBase.h"
#include "WCOGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/FloorSpawner/WCOFloorSpawner.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"
#include "WineCellar/Shelf/WCOShelfBase.h"
#include "WineCellar/UI/WCOHUD.h"
#include "WineCellar/UI/WCOMasterUI.h"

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
			// 1. Restore the Active Sorting Mode
			const FString ModeStr = GI->CurrentSaveData->SelectedGameMode;
			
			if (ModeStr == TEXT("Grape")) ActiveSortingMode = EWCOSortingMode::PerGrape;
			else if (ModeStr == TEXT("Region")) ActiveSortingMode = EWCOSortingMode::PerRegion;
			else ActiveSortingMode = EWCOSortingMode::PerBottle;
			
			if (GI->CurrentSaveData->SavedBottles.IsEmpty())
			{
				// NEW GAME: Randomize shelves and spawn new bottles
				GenerateNewLevel();
			}
			else
			{
				// CONTINUED GAME: Restore the shelf stickers and rules first
				TArray<AActor*> ShelfActors;
				UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);
				
				for (AActor* Actor : ShelfActors)
				{
					if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
					{
						Shelf->ActiveMode = ActiveSortingMode;
						
						// Match the level shelf to its saved configuration
						for (const FSavedShelfData& SavedShelf : GI->CurrentSaveData->SavedShelves)
						{
							if (SavedShelf.ShelfName == Shelf->GetFName())
							{
								Shelf->ActiveQuotas = SavedShelf.SavedQuotas;
								Shelf->UpdateVisualStickers();
								break;
							}
						}
					}
				}
				
				// Now that the shelves know what they accept, load the physical bottles
				LoadCellarState();
			}
		}
	}
	
	// 3. Start the autosave timer
	GetWorld()->GetTimerManager().SetTimer(AutosaveTimerHandle, this, &AWCOGameModeBase::TriggerAutosave, 300.0f, true);
}

void AWCOGameModeBase::TriggerAutosave()
{
	SaveCellarState();
	
	// 1. Flash the UI Indicator
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (const AWCOHUD* HUD = Cast<AWCOHUD>(PC->GetHUD()))
		{
			if (HUD->MasterUIInstance)
			{
				HUD->MasterUIInstance->ShowAutosaveIndicator();
			}
		}
	}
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

					// Find exactly which slot this bottle is sitting in!
					if (const AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(ParentActor))
					{
						const FVector BottleLocalLoc = Bottle->GetRootComponent()->GetRelativeLocation();
						
						// Default to -1 so we don't accidentally load into slot 0 if something goes wrong
						NewBottleData.ShelfSlotIndex = -1; 
						
						for (int32 i = 0; i < Shelf->GridSlots.Num(); ++i)
						{
							// Compare the bottle's local location to the grid slot's location (with a 2cm tolerance for floating point rounding)
							if (Shelf->GridSlots[i].LocalLocation.Equals(BottleLocalLoc, 2.0f))
							{
								NewBottleData.ShelfSlotIndex = i;
								break;
							}
						}
					}
				}
				else
				{
					// If it's just lying on the floor, ensure it has no parent or slot index
					NewBottleData.ParentShelfName = NAME_None;
					NewBottleData.ShelfSlotIndex = -1;
				}
				
				GI->CurrentSaveData->SavedBottles.Add(NewBottleData);
			}
		}
	}
	
	GI->CurrentSaveData->SavedShelves.Empty();
	
	TArray<AActor*> ShelfActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);
	
	for (AActor* Actor : ShelfActors)
	{
		if (const AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			FSavedShelfData ShelfData;
			ShelfData.ShelfName = Shelf->GetFName();
			ShelfData.SavedQuotas = Shelf->ActiveQuotas;
			
			GI->CurrentSaveData->SavedShelves.Add(ShelfData);
		}
	}

	GI->SaveGame();
	UE_LOG(LogTemp, Warning, TEXT("Saved %d bottles to disk!"), FoundBottles.Num());
}

void AWCOGameModeBase::LoadCellarState()
{
	const UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData || !BottleClass) return;

	// 1. Build a quick lookup map of all shelves in the level to avoid slow searches during the loop
	TArray<AActor*> ShelfActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);
	
	TMap<FName, AWCOShelfBase*> ShelfMap;
	for (AActor* Actor : ShelfActors)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			ShelfMap.Add(Shelf->GetFName(), Shelf);
		}
	}

	// 2. Spawn and configure the bottles
	for (const FSavedBottleData& SavedBottle : GI->CurrentSaveData->SavedBottles)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (AWCOBottleBase* SpawnedBottle = GetWorld()->SpawnActor<AWCOBottleBase>(BottleClass, SavedBottle.WorldTransform, SpawnParams))
		{
			SpawnedBottle->WineRowName = SavedBottle.WineRowName;

			if (WineDatabaseTable && !SavedBottle.WineRowName.IsNone())
			{
				static const FString ContextString(TEXT("CellarLoad"));
				if (const FWineData* FoundData = WineDatabaseTable->FindRow<FWineData>(SavedBottle.WineRowName, ContextString))
				{
					SpawnedBottle->InitializeWine(*FoundData);
				}
			}

			SpawnedBottle->OnPlaced();

			// 3. Re-link the bottle to its shelf's internal grid memory
			if (!SavedBottle.ParentShelfName.IsNone())
			{
				if (AWCOShelfBase** FoundShelf = ShelfMap.Find(SavedBottle.ParentShelfName))
				{
					AWCOShelfBase* Shelf = *FoundShelf;
					
					if (Shelf->GridSlots.IsValidIndex(SavedBottle.ShelfSlotIndex))
					{
						// Mark the slot as taken so the player can't place a second bottle inside it
						Shelf->GridSlots[SavedBottle.ShelfSlotIndex].bIsOccupied = true;
						
						// Store the RowName so CountBottlesMatchingQuota can read it
						Shelf->GridSlots[SavedBottle.ShelfSlotIndex].StoredWineRow = SavedBottle.WineRowName;
						
						// Reattach the physical mesh to the shelf for a clean hierarchy
						SpawnedBottle->AttachToComponent(Shelf->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
					}
				}
			}
		}
	}
	
	// 4. Now that all grids are populated, tell every shelf to count its bottles and update its UI stickers
	for (AActor* Actor : ShelfActors)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			Shelf->UpdateVisualStickers();
		}
	}
	
	UE_LOG(LogTemp, Warning, TEXT("Loaded %d bottles into the cellar!"), GI->CurrentSaveData->SavedBottles.Num());
}

void AWCOGameModeBase::GenerateNewLevel()
{
	if (!WineDatabaseTable) return;

	// 1. Gather all shelves and the spawner from the level
	TArray<AActor*> ShelfActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);
	
	TArray<AActor*> SpawnerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOFloorSpawner::StaticClass(), SpawnerActors);
	AWCOFloorSpawner* FloorSpawner = SpawnerActors.IsValidIndex(0) ? Cast<AWCOFloorSpawner>(SpawnerActors[0]) : nullptr;

	if (ShelfActors.IsEmpty() || !FloorSpawner) return;

	// 2. Discover which categories actually exist in the database (so we don't request a wine that doesn't exist)
	TArray<int32> AvailableCategories;
	TArray<FName> AllRowNames = WineDatabaseTable->GetRowNames();
	for (const FName& RowName : AllRowNames)
	{
		if (const FWineData* WineData = WineDatabaseTable->FindRow<FWineData>(RowName, TEXT("Gen"), false))
		{
			int32 CatValue = 0;
			if (ActiveSortingMode == EWCOSortingMode::PerGrape) CatValue = static_cast<int32>(WineData->GrapeType);
			else if (ActiveSortingMode == EWCOSortingMode::PerRegion) CatValue = static_cast<int32>(WineData->Region);
			else if (ActiveSortingMode == EWCOSortingMode::PerBottle) CatValue = static_cast<int32>(WineData->BottleStyle);

			if (CatValue != 0) AvailableCategories.AddUnique(CatValue);
		}
	}

	if (AvailableCategories.IsEmpty()) return;

	TArray<FWCOCategoryQuota> GlobalManifest;

	// 3. Configure each shelf mathematically
	for (AActor* Actor : ShelfActors)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			Shelf->ActiveQuotas.Empty();
			Shelf->ActiveMode = ActiveSortingMode;

			const int32 Capacity = Shelf->GridSlots.Num();
			if (Capacity <= 0) continue;

			// Decide if this shelf gets 1 or 2 quotas (mixed shelf)
			const int32 NumQuotas = FMath::RandRange(1, FMath::Min(2, AvailableCategories.Num()));
			const int32 SlotsPerQuota = Capacity / NumQuotas;
			const int32 Remainder = Capacity % NumQuotas;

			// Shuffle the available categories so shelves get different targets
			TArray<int32> ShuffledCategories = AvailableCategories;
			for (int32 i = 0; i < ShuffledCategories.Num() - 1; ++i)
			{
				ShuffledCategories.Swap(i, i + FMath::RandHelper(ShuffledCategories.Num() - i));
			}

			// Generate the quotas for this specific shelf
			for (int32 i = 0; i < NumQuotas; ++i)
			{
				FWCOCategoryQuota NewQuota;
				NewQuota.TargetAmount = SlotsPerQuota + (i == 0 ? Remainder : 0);
				
				if (ActiveSortingMode == EWCOSortingMode::PerGrape) NewQuota.GrapeTarget = static_cast<EWineGrape>(ShuffledCategories[i]);
				else if (ActiveSortingMode == EWCOSortingMode::PerRegion) NewQuota.RegionTarget = static_cast<EWineRegion>(ShuffledCategories[i]);
				else if (ActiveSortingMode == EWCOSortingMode::PerBottle) NewQuota.StyleTarget = static_cast<EBottleStyle>(ShuffledCategories[i]);
				
				Shelf->ActiveQuotas.Add(NewQuota);
				GlobalManifest.Add(NewQuota);
			}

			// Update the physical 3D UI tags
			Shelf->UpdateVisualStickers();
		}
	}

	// 4. Send the final compiled manifest to the factory floor
	FloorSpawner->GenerateFromManifest(GlobalManifest, WineDatabaseTable, ActiveSortingMode);
}

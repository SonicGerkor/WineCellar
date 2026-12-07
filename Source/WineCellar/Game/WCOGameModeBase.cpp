// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOGameModeBase.h"
#include "WCOGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/FloorSpawner/WCOFloorSpawner.h"
#include "WineCellar/SaveGame/WCOSaveGame.h"
#include "WineCellar/Shelf/WCOShelfBase.h"
#include "WineCellar/Subsystems/WCOBottleRenderSubsystem.h"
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
	GetWorld()->GetTimerManager().SetTimer(AutosaveTimerHandle, this, &AWCOGameModeBase::TriggerAutosave, 20.0f, true);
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

UStaticMesh* AWCOGameModeBase::ResolveBottleMesh(const FName& WineRowName) const
{
	// 1. Check the per-style mesh map first (ready for your 4 meshes tomorrow)
	if (WineDatabaseTable && !WineRowName.IsNone())
	{
		static const FString ContextString(TEXT("ResolveBottleMesh"));
		if (const FWineData* FoundData = WineDatabaseTable->FindRow<FWineData>(WineRowName, ContextString, false))
		{
			if (const TObjectPtr<UStaticMesh>* MappedMesh = BottleStyleMeshes.Find(FoundData->BottleStyle))
			{
				if (IsValid(*MappedMesh))
				{
					return *MappedMesh;
				}
			}
		}
	}

	// 2. Fallback: grab the placeholder StaticMesh directly from BP_BottleBase's Class Default Object
	if (BottleClass)
	{
		if (const AWCOBottleBase* DefaultBottle = Cast<AWCOBottleBase>(BottleClass->GetDefaultObject()))
		{
			if (DefaultBottle->BottleMesh)
			{
				return DefaultBottle->BottleMesh->GetStaticMesh();
			}
		}
	}

	return nullptr;
}

void AWCOGameModeBase::SaveCellarState()
{
	UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData) return;

	GI->CurrentSaveData->SavedBottles.Empty();
	GI->CurrentSaveData->SavedShelves.Empty();

	int32 SavedFloorCount = 0;
	int32 SavedShelvedCount = 0;

	// 1. Save remaining live bottle actors (floor bottles or a bottle currently held by the player)
	if (BottleClass)
	{
		TArray<AActor*> FoundBottles;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), BottleClass, FoundBottles);

		for (AActor* Actor : FoundBottles)
		{
			const AWCOBottleBase* Bottle = Cast<AWCOBottleBase>(Actor);
			if (!Bottle) continue;

			// Skip bottles mid-flight or still attached to a shelf—their slot is already reserved in GridSlots
			// and will be saved cleanly in Step 2 (prevents duplicates if autosave fires mid-flight)
			if (Bottle->IsFlyingToSlot() || Cast<AWCOShelfBase>(Bottle->GetAttachParentActor()))
			{
				continue;
			}

			FSavedBottleData FloorBottleData;
			FloorBottleData.WorldTransform = Bottle->GetActorTransform();
			FloorBottleData.WineRowName = Bottle->WineRowName;
			FloorBottleData.ParentShelfName = NAME_None;
			FloorBottleData.ShelfSlotIndex = -1;

			GI->CurrentSaveData->SavedBottles.Add(FloorBottleData);
			SavedFloorCount++;
		}
	}

	// Grab the default bottle scale once so shelved ISM instances match BP_BottleBase even if a shelf is scaled
	FVector DefaultBottleScale = FVector::OneVector;
	if (BottleClass)
	{
		if (const AWCOBottleBase* DefaultBottle = Cast<AWCOBottleBase>(BottleClass->GetDefaultObject()))
		{
			if (DefaultBottle->BottleMesh)
			{
				DefaultBottleScale = DefaultBottle->BottleMesh->GetRelativeScale3D();
			}
		}
	}

	// 2. Save every shelf's quotas AND reconstruct shelved bottle data directly from GridSlots
	TArray<AActor*> ShelfActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);

	for (AActor* Actor : ShelfActors)
	{
		const AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor);
		if (!Shelf) continue;

		FSavedShelfData ShelfData;
		ShelfData.ShelfName = Shelf->GetFName();
		ShelfData.SavedQuotas = Shelf->ActiveQuotas;
		GI->CurrentSaveData->SavedShelves.Add(ShelfData);

		const FTransform& ShelfTransform = Shelf->GetActorTransform();
		const FQuat SlotWorldRot = ShelfTransform.TransformRotation(Shelf->BottleRestingRotation.Quaternion());

		for (int32 SlotIndex = 0; SlotIndex < Shelf->GridSlots.Num(); ++SlotIndex)
		{
			const FCellarSlot& Slot = Shelf->GridSlots[SlotIndex];
			if (!Slot.bIsOccupied) continue;

			FSavedBottleData ShelvedBottleData;
			ShelvedBottleData.WineRowName = Slot.StoredWineRow;
			ShelvedBottleData.ParentShelfName = Shelf->GetFName();
			ShelvedBottleData.ShelfSlotIndex = SlotIndex;

			const FVector SlotWorldLoc = ShelfTransform.TransformPosition(Slot.LocalLocation);
			ShelvedBottleData.WorldTransform = FTransform(SlotWorldRot, SlotWorldLoc, DefaultBottleScale);

			GI->CurrentSaveData->SavedBottles.Add(ShelvedBottleData);
			SavedShelvedCount++;
		}
	}

	GI->SaveGame();
	UE_LOG(LogTemp, Warning, TEXT("Saved %d shelved bottles and %d floor bottles to disk!"), SavedShelvedCount, SavedFloorCount);
}

void AWCOGameModeBase::LoadCellarState()
{
	const UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance());
	if (!GI || !GI->CurrentSaveData || !BottleClass) return;

	UWCOBottleRenderSubsystem* RenderSubsystem = GetWorld()->GetSubsystem<UWCOBottleRenderSubsystem>();
	if (RenderSubsystem)
	{
		// Prevents duplicate instances if LoadCellarState is ever triggered mid-session (e.g., F9 debug key)
		RenderSubsystem->ClearAllInstances();
	}

	// 1. Build a quick lookup map of all shelves and reset their grid occupancy
	TArray<AActor*> ShelfActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AWCOShelfBase::StaticClass(), ShelfActors);

	TMap<FName, AWCOShelfBase*> ShelfMap;
	for (AActor* Actor : ShelfActors)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			for (FCellarSlot& Slot : Shelf->GridSlots)
			{
				Slot.bIsOccupied = false;
				Slot.StoredWineRow = NAME_None;
			}
			ShelfMap.Add(Shelf->GetFName(), Shelf);
		}
	}

	int32 LoadedShelvedCount = 0;
	int32 LoadedFloorCount = 0;

	// 2. Load each saved bottle as either a lightweight ISM instance (shelved) or an interactive actor (floor)
	for (const FSavedBottleData& SavedBottle : GI->CurrentSaveData->SavedBottles)
	{
		if (!SavedBottle.ParentShelfName.IsNone())
		{
			// SHELVED BOTTLE: No SpawnActor! Update shelf grid memory and push directly to the ISM subsystem
			if (AWCOShelfBase** FoundShelf = ShelfMap.Find(SavedBottle.ParentShelfName))
			{
				AWCOShelfBase* Shelf = *FoundShelf;

				if (Shelf->GridSlots.IsValidIndex(SavedBottle.ShelfSlotIndex))
				{
					Shelf->GridSlots[SavedBottle.ShelfSlotIndex].bIsOccupied = true;
					Shelf->GridSlots[SavedBottle.ShelfSlotIndex].StoredWineRow = SavedBottle.WineRowName;

					if (RenderSubsystem)
					{
						if (UStaticMesh* TargetMesh = ResolveBottleMesh(SavedBottle.WineRowName))
						{
							RenderSubsystem->AddStaticBottle(TargetMesh, SavedBottle.WorldTransform, {});
							LoadedShelvedCount++;
						}
					}
				}
			}
		}
		else
		{
			// FLOOR BOTTLE: Spawn a real interactive actor so the player can still pick it up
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

				LoadedFloorCount++;
			}
		}
	}

	// 3. Recount quotas and redraw all shelf UI stickers
	for (AActor* Actor : ShelfActors)
	{
		if (AWCOShelfBase* Shelf = Cast<AWCOShelfBase>(Actor))
		{
			Shelf->UpdateVisualStickers();
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Loaded %d shelved ISM instances and %d floor bottle actors!"), LoadedShelvedCount, LoadedFloorCount);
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

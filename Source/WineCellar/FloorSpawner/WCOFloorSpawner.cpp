// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOFloorSpawner.h"
#include "Components/BoxComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/DataTable.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/Game/WCOGameModeBase.h"
#include "WineCellar/Shelf/WCOTypes.h"

AWCOFloorSpawner::AWCOFloorSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	SpawnVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnVolume"));
	RootComponent = SpawnVolume;
	SpawnVolume->SetBoxExtent(FVector(100.f, 100.f, 25.f));
	SpawnVolume->SetCollisionProfileName(TEXT("NoCollision"));
}

void AWCOFloorSpawner::GenerateFromManifest(const TArray<FWCOCategoryQuota>& Manifest, UDataTable* DB, EWCOSortingMode Mode)
{
	if (!DB || !BottleClass) return;

	TArray<FName> AllRowNames = DB->GetRowNames();
	static const FString ContextString(TEXT("SpawnManifest"));

	for (const FWCOCategoryQuota& Quota : Manifest)
	{
		// 1. Find all wines in the database that match this specific quota requirement
		TArray<FName> MatchingWines;
		for (const FName& RowName : AllRowNames)
		{
			if (const FWineData* WineData = DB->FindRow<FWineData>(RowName, ContextString, false))
			{
				bool bMatches = false;
				if (Mode == EWCOSortingMode::PerGrape && WineData->GrapeType == Quota.GrapeTarget) bMatches = true;
				else if (Mode == EWCOSortingMode::PerRegion && WineData->Region == Quota.RegionTarget) bMatches = true;
				else if (Mode == EWCOSortingMode::PerBottle && WineData->BottleStyle == Quota.StyleTarget) bMatches = true;

				if (bMatches) MatchingWines.Add(RowName);
			}
		}

		if (MatchingWines.IsEmpty()) continue;

		// 2. Spawn the exact amount of bottles requested by this quota
		for (int32 i = 0; i < Quota.TargetAmount; ++i)
		{
			const FName SelectedRowName = MatchingWines[FMath::RandRange(0, MatchingWines.Num() - 1)];
			const FWineData* SelectedData = DB->FindRow<FWineData>(SelectedRowName, ContextString);

			FVector RandomLoc = UKismetMathLibrary::RandomPointInBoundingBox(SpawnVolume->GetComponentLocation(), SpawnVolume->GetScaledBoxExtent());
			FRotator RandomRot = FRotator(FMath::RandRange(0.f, 360.f), FMath::RandRange(0.f, 360.f), FMath::RandRange(0.f, 360.f));

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			
			if (AWCOBottleBase* NewBottle = GetWorld()->SpawnActor<AWCOBottleBase>(BottleClass, RandomLoc, RandomRot, SpawnParams))
			{
				// Crucial: Store the Row Name so the Save System can remember this bottle later!
				NewBottle->WineRowName = SelectedRowName;
				NewBottle->InitializeWine(*SelectedData);
			}
		}
	}
}

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WCOFloorSpawner.generated.h"

struct FWCOCategoryQuota;
class AWCOBottleBase;
class UBoxComponent;
class UDataTable;
enum class EWCOSortingMode : uint8;

UCLASS()
class WINECELLAR_API AWCOFloorSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AWCOFloorSpawner();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawner")
	UBoxComponent* SpawnVolume;

	// The Blueprint class to spawn
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner Config")
	TSubclassOf<AWCOBottleBase> BottleClass;

	// Called by the Game Mode once the shelves are configured
	void GenerateFromManifest(const TArray<FWCOCategoryQuota>& Manifest, UDataTable* DB, EWCOSortingMode Mode);
};

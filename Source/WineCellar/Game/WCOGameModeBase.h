// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WineCellar/Actors/WCOWineDBEnums.h"
#include "WCOGameModeBase.generated.h"

UENUM(BlueprintType)
enum class EWCOSortingMode : uint8
{
	None		UMETA(DisplayName = "None (Free Placement)"),
	PerGrape	UMETA(DisplayName = "Per Grape Variety"),
	PerBottle	UMETA(DisplayName = "Per Bottle Style"),
	PerRegion	UMETA(DisplayName = "Per Wine Location")
};

UCLASS()
class WINECELLAR_API AWCOGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	
	AWCOGameModeBase();
	
	// Gathers all physical bottles in the level and saves them to the Game Instance
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void SaveCellarState();

	// Reads the Game Instance memory and spawns the bottles when the map opens
	UFUNCTION(BlueprintCallable, Category = "Save System")
	void LoadCellarState();
	
	// Generates the level dynamically if no save file exists
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void GenerateNewLevel();
	
	UFUNCTION(BlueprintCallable, Category = "Sorting Rules")
	EWCOSortingMode GetActiveSortingMode() const { return ActiveSortingMode; }
	
	UFUNCTION(BlueprintPure, Category = "Save System")
	FORCEINLINE UDataTable* GetWineDatabase() const { return WineDatabaseTable; }
	
	UFUNCTION(BlueprintPure, Category = "Sorting Rules")
	FString GetActiveSortingRuleText() const
	{
		switch (ActiveSortingMode)
		{
			case EWCOSortingMode::PerGrape: return TEXT("Grape Type");
			case EWCOSortingMode::PerRegion: return TEXT("Region");
			case EWCOSortingMode::PerBottle: return TEXT("Bottle Style");
			default: return TEXT("Free Placement");
		}
	}

protected:
	
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sorting Rules")
	EWCOSortingMode ActiveSortingMode;

	// The base class for your bottles so the spawner knows what to spawn
	UPROPERTY(EditDefaultsOnly, Category = "Save System")
	TSubclassOf<AActor> BottleClass;
	
	// The master database used to reconstruct saved bottles
	UPROPERTY(EditDefaultsOnly, Category = "Save System")
	UDataTable* WineDatabaseTable;
	
	UPROPERTY(EditDefaultsOnly, Category = "Save System")
	TMap<EBottleStyle, TObjectPtr<UStaticMesh>> BottleStyleMeshes;
	
private:
	
	FTimerHandle AutosaveTimerHandle;
	
	UFUNCTION()
	void TriggerAutosave();
	
	UStaticMesh* ResolveBottleMesh(const FName& WineRowName) const;
};

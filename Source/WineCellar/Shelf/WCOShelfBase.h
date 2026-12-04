// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WCOTypes.h"
#include "GameFramework/Actor.h"
#include "WineCellar/Interfaces/WCOInteractable.h"
#include "WCOShelfBase.generated.h"

class UWCOShelfStickerWidget;
class UWidgetComponent;
enum class EWCOSortingMode : uint8;
struct FWineData;
class UStaticMeshComponent;
class UTextRenderComponent;

USTRUCT(BlueprintType)
struct FCellarSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere)
	FVector LocalLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere)
	bool bIsOccupied = false;

	UPROPERTY(VisibleAnywhere)
	FName StoredWineRow = NAME_None;
};

UCLASS()
class WINECELLAR_API AWCOShelfBase : public AActor, public IWCOInteractable
{
	GENERATED_BODY()
	
public:	
	
	AWCOShelfBase();
	
	virtual void Interact(AWCOCharacter* Interactor) override;
	virtual void Highlight() override;
	virtual void Unhighlight() override;
	
	// Keep a reference to the current mode to make validation easy
	EWCOSortingMode ActiveMode;
	
	// The lightweight array replacing your component list
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	TArray<FCellarSlot> GridSlots;

	// How many bottles fit horizontally on one plank.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	int32 GridColumns = 10;

	// How many planks/shelves exist vertically.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	int32 GridRows = 5;

	// The distance (in cm) between each bottle side-to-side.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	float SpacingX = 15.0f;

	// The height (in cm) between each plank.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	float SpacingZ = 30.0f;
	
	// Offsets the entire grid (use Z to lift off the bottom plank, Y to adjust shelf depth)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FVector GridStartOffset = FVector(0.0f, 0.0f, 12.0f);

	// Local rotation applied to placed bottles and editor preview boxes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FRotator BottleRestingRotation = FRotator(0.0f, 0.0f, 90.0f);

	// Overriding this allows the grid to generate instantly in the Editor
	virtual void OnConstruction(const FTransform& Transform) override;
	
	// The physical frame of the shelf
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ShelfMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UWidgetComponent* TopQuotaSticker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UWidgetComponent* MiddleQuotaSticker;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UWCOShelfStickerWidget> StickerWidgetClass;
	
	UFUNCTION(BlueprintCallable, Category = "Sorting Rules")
	void UpdateVisualStickers();
	
	// MAP: Uses your Game Mode enum as the key to map multiple quotas
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sorting Rules")
	TMap<EWCOSortingMode, FWCOModeQuotas> QuotasPerGameMode;

	// The active quotas loaded when the map starts
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sorting Rules")
	TArray<FWCOCategoryQuota> ActiveQuotas;

	// The Slot calls this when the player clicks to place a bottle
	UFUNCTION(BlueprintCallable, Category = "Sorting Rules")
	bool CanAcceptBottle(const FWineData& BottleData);
	
	UFUNCTION(BlueprintPure, Category = "Shelf State")
	FORCEINLINE bool IsShelfComplete() const { return bHasAwardedCompletionXP; }

protected:
	
	virtual void BeginPlay() override;
	
private:
	
	void EvaluateShelfCompletion(AWCOCharacter* Interactor);
	bool BottleMatchesQuota(const FWineData& BottleData, const FWCOCategoryQuota& Quota) const;
	int32 CountBottlesMatchingQuota(const FWCOCategoryQuota& Quota) const;
	FString GetQuotaDisplayName(const FWCOCategoryQuota& Quota) const;
	
	bool bHasAwardedCompletionXP = false;
};

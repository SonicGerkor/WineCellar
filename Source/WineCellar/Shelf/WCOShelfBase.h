// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WCOTypes.h"
#include "GameFramework/Actor.h"
#include "WineCellar/Interfaces/WCOInteractable.h"
#include "WCOShelfBase.generated.h"

enum class EWCOSortingMode : uint8;
struct FWineData;
class UStaticMeshComponent;
class UWCOSlotComponent;
class UTextRenderComponent;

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
	
	// The physical frame of the shelf
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ShelfMesh;
	
	// The 3D text sticker on the shelf
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UTextRenderComponent* CategoryLabel;

	// Dynamically populated array of all slots attached to this shelf
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slots")
	TArray<UWCOSlotComponent*> ShelfSlots;
	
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
	void UpdateVisualSticker();
	
	// Now passes the whole quota so we can check the correct variable based on the active mode
	bool BottleMatchesQuota(const FWineData& BottleData, const FWCOCategoryQuota& Quota);
	
	bool bHasAwardedCompletionXP = false;
};

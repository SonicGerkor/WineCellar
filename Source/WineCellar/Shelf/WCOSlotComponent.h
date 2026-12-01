// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WCOSlotComponent.generated.h"

class AWCOBottleBase;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WINECELLAR_API UWCOSlotComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	
	UWCOSlotComponent();

	// --- Grid Placement Rules ---
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	int32 MaxCapacity = 20;

	// Where the FIRST bottle is placed relative to the center of the slot
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	FVector StartOffset = FVector(0.f, -40.f, 0.f);

	// The distance added between each subsequent bottle (e.g., spacing along the Y axis)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	FVector Spacing = FVector(0.f, 10.f, 0.f);

	// The default rotation for bottles placed here (replacing the hardcoded 90-degree fix)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	FRotator DefaultBottleRotation = FRotator(90.f, 0.f, 0.f);

	// --- State Tracking ---
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slot State")
	TArray<AWCOBottleBase*> StoredBottles;

	// --- Visual Feedback ---
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	UStaticMeshComponent* HighlightMesh;

	// --- Functions ---
	
	bool IsFull() const;
	FTransform GetNextBottleTransform() const;
	
	void ShowFeedback(bool bSuccess);

protected:
	
	virtual void BeginPlay() override;

private:
	
	UPROPERTY()
	UMaterialInstanceDynamic* HighlightMID;

	FTimerHandle FeedbackTimerHandle;
	void HideFeedback();
};

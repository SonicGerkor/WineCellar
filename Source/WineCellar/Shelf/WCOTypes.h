// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WineCellar/Actors/WCOWineDBEnums.h"
#include "WCOTypes.generated.h"

USTRUCT(BlueprintType)
struct FWCOCategoryQuota
{
	GENERATED_BODY()

	// The Level Designer fills out ONLY the one relevant to the current sorting mode
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWineGrape GrapeTarget = EWineGrape::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWineRegion RegionTarget = EWineRegion::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EBottleStyle StyleTarget = EBottleStyle::Bordeaux; // Assuming Bordeaux is your default/none

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TargetAmount = 0;
};

USTRUCT(BlueprintType)
struct FWCOModeQuotas
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FWCOCategoryQuota> Quotas;
};

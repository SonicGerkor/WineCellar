// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WCOBottleRenderSubsystem.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class WINECELLAR_API UWCOBottleRenderSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	
	virtual void Deinitialize() override;

	/**
	 * Adds a non-interactive, zero-collision static bottle instance to the world.
	 * Creates an ISM component automatically on the first time a given StaticMesh is seen.
	 * Optional CustomData drives PerInstanceCustomData floats in your Master Material (e.g., tint, label index).
	 */
	UFUNCTION(BlueprintCallable, Category = "WineCellar|Rendering")
	int32 AddStaticBottle(UStaticMesh* BottleMesh, const FTransform& WorldTransform, const TArray<float>& CustomData);

	/** Removes all rendered bottle instances (useful if resetting a level without reloading the map). */
	UFUNCTION(BlueprintCallable, Category = "WineCellar|Rendering")
	void ClearAllInstances();

private:
	
	UInstancedStaticMeshComponent* GetOrCreateISM(UStaticMesh* BottleMesh, int32 NumCustomFloats);

	// Lightweight transient actor that owns the ISM components in this World
	UPROPERTY()
	TObjectPtr<AActor> HostActor = nullptr;

	// One ISM per unique bottle mesh (e.g., Bordeaux, Burgundy, Champagne -> ~4-6 draw calls total)
	UPROPERTY()
	TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>> MeshToISMMap;
};

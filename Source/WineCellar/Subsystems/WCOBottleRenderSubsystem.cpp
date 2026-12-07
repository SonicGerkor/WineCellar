// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOBottleRenderSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

void UWCOBottleRenderSubsystem::Deinitialize()
{
	MeshToISMMap.Empty();

	if (IsValid(HostActor))
	{
		HostActor->Destroy();
	}
	HostActor = nullptr;

	Super::Deinitialize();
}

int32 UWCOBottleRenderSubsystem::AddStaticBottle(UStaticMesh* BottleMesh, const FTransform& WorldTransform, const TArray<float>& CustomData)
{
	if (!BottleMesh || !GetWorld())
	{
		return INDEX_NONE;
	}

	UInstancedStaticMeshComponent* ISM = GetOrCreateISM(BottleMesh, CustomData.Num());
	if (!ISM)
	{
		return INDEX_NONE;
	}

	// Add in world space so it lands in the exact slot transform
	const int32 InstanceIndex = ISM->AddInstance(WorldTransform, true);

	if (CustomData.Num() > 0 && InstanceIndex != INDEX_NONE)
	{
		ISM->SetCustomData(InstanceIndex, CustomData, true);
	}

	return InstanceIndex;
}

void UWCOBottleRenderSubsystem::ClearAllInstances()
{
	for (TTuple<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : MeshToISMMap)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->ClearInstances();
		}
	}
}

UInstancedStaticMeshComponent* UWCOBottleRenderSubsystem::GetOrCreateISM(UStaticMesh* BottleMesh, int32 NumCustomFloats)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* ExistingISM = MeshToISMMap.Find(BottleMesh))
	{
		if (IsValid(*ExistingISM))
		{
			return *ExistingISM;
		}
	}

	UWorld* World = GetWorld();
	if (!World) return nullptr;

	// Lazily spawn a single invisible host actor at the world origin
	if (!IsValid(HostActor))
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		HostActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (!HostActor)
		{
			return nullptr;
		}

		USceneComponent* RootComp = NewObject<USceneComponent>(HostActor, TEXT("BottleRenderRoot"));
		HostActor->SetRootComponent(RootComp);
		RootComp->RegisterComponent();
	}

	UInstancedStaticMeshComponent* NewISM = NewObject<UInstancedStaticMeshComponent>(HostActor);
	NewISM->SetStaticMesh(BottleMesh);

	// Movable allows runtime AddInstance without warnings; zero collision since bottles never leave shelves
	NewISM->SetMobility(EComponentMobility::Movable);
	NewISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NewISM->SetGenerateOverlapEvents(false);
	NewISM->CanCharacterStepUpOn = ECB_No;
	NewISM->NumCustomDataFloats = NumCustomFloats;

	NewISM->AttachToComponent(HostActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	NewISM->RegisterComponent();

	MeshToISMMap.Add(BottleMesh, NewISM);
	return NewISM;
}

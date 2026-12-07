// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOShelfBase.h"
#include "WCOTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Character/WCOCharacter.h"
#include "WineCellar/Game/WCOGameInstance.h"
#include "WineCellar/Game/WCOGameModeBase.h"
#include "WineCellar/Skills/WCOSkillComponent.h"
#include "WineCellar/UI/WCOHUD.h"
#include "WineCellar/UI/WCOMasterUI.h"
#include "DrawDebugHelpers.h"
#include "Components/WidgetComponent.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/UI/WCOShelfStickerWidget.h"

AWCOShelfBase::AWCOShelfBase()
{
	PrimaryActorTick.bCanEverTick = false;

	ShelfMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShelfMesh"));
	RootComponent = ShelfMesh;
	
	auto ConfigureStickerComponent = [this](UWidgetComponent* StickerComp)
	{
		StickerComp->SetupAttachment(RootComponent);
		StickerComp->SetDrawSize(FVector2D(256.0f, 96.0f));
		StickerComp->SetRelativeScale3D(FVector(0.05f)); // ~12.8cm x 4.8cm tag in world space
		StickerComp->SetManuallyRedraw(true);            // Zero per-frame render cost
		StickerComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StickerComp->SetTwoSided(false);
	};

	TopQuotaSticker = CreateDefaultSubobject<UWidgetComponent>(TEXT("TopQuotaSticker"));
	ConfigureStickerComponent(TopQuotaSticker);

	MiddleQuotaSticker = CreateDefaultSubobject<UWidgetComponent>(TEXT("MiddleQuotaSticker"));
	ConfigureStickerComponent(MiddleQuotaSticker);
}

void AWCOShelfBase::BeginPlay()
{
	Super::BeginPlay();

	// Fetch the active mode from the Game Mode
	if (const AWCOGameModeBase* CurrentGM = Cast<AWCOGameModeBase>(UGameplayStatics::GetGameMode(this)))
	{
		ActiveMode = CurrentGM->GetActiveSortingMode();

		// Load the specific quotas for this mode
		if (QuotasPerGameMode.Contains(ActiveMode))
		{
			ActiveQuotas = QuotasPerGameMode[ActiveMode].Quotas;
		}
	}
	
	UpdateVisualStickers();
}

bool AWCOShelfBase::BottleMatchesQuota(const FWineData& BottleData, const FWCOCategoryQuota& Quota) const
{
	switch (ActiveMode)
	{
	case EWCOSortingMode::PerGrape:
		return BottleData.GrapeType == Quota.GrapeTarget;
			
	case EWCOSortingMode::PerRegion:
		return BottleData.Region == Quota.RegionTarget;
			
	case EWCOSortingMode::PerBottle:
		return BottleData.BottleStyle == Quota.StyleTarget;
			
	case EWCOSortingMode::None:
	default:
		return true;
	}
}

void AWCOShelfBase::Interact(AWCOCharacter* Interactor)
{
	if (!Interactor) return;

	AWCOBottleBase* BottleToPlace = Interactor->GetNextBottleToPlace();
	if (!BottleToPlace || !CanAcceptBottle(BottleToPlace->GetBottleData())) return;

	int32 TargetSlotIndex = -1;
	int32 SlotOffset = 0;

	// Loop through each active rule on this shelf
	for (const FWCOCategoryQuota& Quota : ActiveQuotas)
	{
		// 1. Does the bottle match this specific rule?
		if (BottleMatchesQuota(BottleToPlace->GetBottleData(), Quota))
		{
			// 2. Is there still room for this specific rule?
			if (CountBottlesMatchingQuota(Quota) < Quota.TargetAmount)
			{
				// 3. Search for an empty physical slot ONLY inside this rule's designated grid zone
				const int32 EndSlot = SlotOffset + Quota.TargetAmount;
				for (int32 i = SlotOffset; i < EndSlot && i < GridSlots.Num(); ++i)
				{
					if (!GridSlots[i].bIsOccupied)
					{
						TargetSlotIndex = i;
						break;
					}
				}
				
				if (TargetSlotIndex != -1)
				{
					break; // Found our slot!
				}
			}
		}
		
		// 4. If it didn't match, shift the starting offset forward by this quota's target amount 
		// (e.g., skips slots 0-9 so the bottom sticker starts searching at slot 10)
		SlotOffset += Quota.TargetAmount;
	}

	if (TargetSlotIndex != -1)
	{
		// Reserve the slot immediately so rapid clicks claim subsequent slots
		GridSlots[TargetSlotIndex].bIsOccupied = true;
		GridSlots[TargetSlotIndex].StoredWineRow = BottleToPlace->WineRowName;
		
		UpdateVisualStickers();

		// Launch the bottle toward its local grid coordinates
		BottleToPlace->FlyToSlot(RootComponent, GridSlots[TargetSlotIndex].LocalLocation, BottleRestingRotation, 0.25f);

		Interactor->RemovePlacedBottle(BottleToPlace);
		EvaluateShelfCompletion(Interactor);

		if (const APlayerController* PC = Cast<APlayerController>(Interactor->GetController()))
		{
			if (const AWCOHUD* HUD = Cast<AWCOHUD>(PC->GetHUD()))
			{
				if (HUD->MasterUIInstance)
				{
					HUD->MasterUIInstance->RefreshProgressText();
				}
			}
		}
	}
	
	if (const APlayerController* PC = Cast<APlayerController>(Interactor->GetController()))
	{
		if (const AWCOHUD* HUD = Cast<AWCOHUD>(PC->GetHUD()))
		{
			if (HUD->MasterUIInstance)
			{
				HUD->MasterUIInstance->RefreshProgressText();
			}
		}
	}
}

void AWCOShelfBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	GridSlots.Empty();

	// Center horizontally on X, and apply GridStartOffset for depth (Y) and height (Z)
	const float StartX = -(GridColumns * SpacingX) / 2.0f + (SpacingX / 2.0f) + GridStartOffset.X;
	const float StartY = GridStartOffset.Y;
	const float StartZ = GridStartOffset.Z;

	for (int32 Row = GridRows - 1; Row >= 0; --Row)
	{
		for (int32 Col = 0; Col < GridColumns; ++Col)
		{
			FCellarSlot NewSlot;
			NewSlot.LocalLocation = FVector(StartX + (Col * SpacingX), StartY, StartZ + (Row * SpacingZ));
			GridSlots.Add(NewSlot);
		}
	}

#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		FlushPersistentDebugLines(GetWorld()); 

		// Apply BottleRestingRotation in the shelf's local space so the preview matches real placement
		const FQuat BoxWorldRot = Transform.TransformRotation(BottleRestingRotation.Quaternion());
		
		for (const FCellarSlot& Slot : GridSlots)
		{
			const FVector WorldLoc = Transform.TransformPosition(Slot.LocalLocation);
			
			// Standing bottle bounds (4cm radius, 15cm half-height) rotated flat by BoxWorldRot
			DrawDebugBox(GetWorld(), WorldLoc, FVector(4.0f, 4.0f, 15.0f), BoxWorldRot, FColor::Green, true, -1.0f, 0, 1.5f);
		}
	}
#endif
}

void AWCOShelfBase::UpdateVisualStickers()
{
	auto RefreshSingleSticker = [this](UWidgetComponent* StickerComp, int32 QuotaIndex)
	{
		if (!StickerComp) return;

		if (!ActiveQuotas.IsValidIndex(QuotaIndex))
		{
			StickerComp->SetVisibility(false);
			return;
		}

		StickerComp->SetVisibility(true);

		if (StickerWidgetClass && StickerComp->GetWidgetClass() != StickerWidgetClass)
		{
			StickerComp->SetWidgetClass(StickerWidgetClass);
		}

		StickerComp->InitWidget();

		if (UWCOShelfStickerWidget* StickerWidget = Cast<UWCOShelfStickerWidget>(StickerComp->GetUserWidgetObject()))
		{
			const FWCOCategoryQuota& Quota = ActiveQuotas[QuotaIndex];
			StickerWidget->UpdateStickerData(
				GetQuotaDisplayName(Quota),
				CountBottlesMatchingQuota(Quota),
				Quota.TargetAmount
			);
			StickerComp->RequestRedraw();
		}
	};

	RefreshSingleSticker(TopQuotaSticker, 0);
	RefreshSingleSticker(MiddleQuotaSticker, 1);
}

bool AWCOShelfBase::CanAcceptBottle(const FWineData& BottleData)
{
	// 1. Verify there is at least one empty slot on the grid
	bool bHasEmptySlot = false;
	for (const FCellarSlot& Slot : GridSlots)
	{
		if (!Slot.bIsOccupied)
		{
			bHasEmptySlot = true;
			break;
		}
	}
	if (!bHasEmptySlot) return false;

	// 2. Allow any bottle in Free Placement mode
	if (ActiveMode == EWCOSortingMode::None) return true;

	// 3. Fetch the Data Table from the Game Mode to inspect already-placed bottles
	const AWCOGameModeBase* CurrentGM = Cast<AWCOGameModeBase>(UGameplayStatics::GetGameMode(this));
	const UDataTable* WineDB = CurrentGM ? CurrentGM->GetWineDatabase() : nullptr;
	if (!WineDB) return false;

	static const FString ContextString(TEXT("QuotaValidation"));

	// 4. Check if the held bottle matches any active quota that hasn't hit its target yet
	for (const FWCOCategoryQuota& Quota : ActiveQuotas)
	{
		if (BottleMatchesQuota(BottleData, Quota))
		{
			int32 CurrentCount = 0;

			for (const FCellarSlot& Slot : GridSlots)
			{
				if (Slot.bIsOccupied && !Slot.StoredWineRow.IsNone())
				{
					// Pass false for bWarnIfRowMissing to avoid log spam during checks
					if (const FWineData* PlacedData = WineDB->FindRow<FWineData>(Slot.StoredWineRow, ContextString, false))
					{
						if (BottleMatchesQuota(*PlacedData, Quota))
						{
							CurrentCount++;
						}
					}
				}
			}

			if (CurrentCount < Quota.TargetAmount)
			{
				return true;
			}
		}
	}

	return false;
}

void AWCOShelfBase::EvaluateShelfCompletion(AWCOCharacter* Interactor)
{
	if (bHasAwardedCompletionXP) return;

	// 1. Loop through the math grid to see if every slot is occupied
	for (const FCellarSlot& Slot : GridSlots)
	{
		if (!Slot.bIsOccupied)
		{
			return; // We found an empty slot, abort!
		}
	}

	// 2. If we make it here, the shelf is 100% full. Award the XP!
	bHasAwardedCompletionXP = true;
	
	if (Interactor)
	{
		if (UWCOSkillComponent* SkillComp = Interactor->FindComponentByClass<UWCOSkillComponent>())
		{
			SkillComp->AddXP(500); // Or whatever your shelf reward is
		}
	}
	
	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		GI->AutosaveGame();
	}
}

int32 AWCOShelfBase::CountBottlesMatchingQuota(const FWCOCategoryQuota& Quota) const
{
	const AWCOGameModeBase* CurrentGM = Cast<AWCOGameModeBase>(UGameplayStatics::GetGameMode(this));
	const UDataTable* WineDB = CurrentGM ? CurrentGM->GetWineDatabase() : nullptr;
	if (!WineDB) return 0;

	static const FString ContextString(TEXT("QuotaCount"));
	int32 CurrentCount = 0;

	for (const FCellarSlot& Slot : GridSlots)
	{
		if (Slot.bIsOccupied && !Slot.StoredWineRow.IsNone())
		{
			if (const FWineData* PlacedData = WineDB->FindRow<FWineData>(Slot.StoredWineRow, ContextString, false))
			{
				if (BottleMatchesQuota(*PlacedData, Quota))
				{
					CurrentCount++;
				}
			}
		}
	}

	return CurrentCount;
}

FString AWCOShelfBase::GetQuotaDisplayName(const FWCOCategoryQuota& Quota) const
{
	switch (ActiveMode)
	{
	case EWCOSortingMode::PerGrape:
		{
			// FindFirstObject searches memory directly without needing the /Script/ path
			if (UEnum* EnumPtr = FindFirstObject<UEnum>(TEXT("EWineGrape")))
			{
				FString Value = EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(Quota.GrapeTarget)).ToString();
				return FString::Printf(TEXT("Grape: %s"), *Value);
			}
			break;
		}
	case EWCOSortingMode::PerRegion:
		{
			if (UEnum* EnumPtr = FindFirstObject<UEnum>(TEXT("EWineRegion")))
			{
				FString Value = EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(Quota.RegionTarget)).ToString();
				return FString::Printf(TEXT("Region: %s"), *Value);
			}
			break;
		}
	case EWCOSortingMode::PerBottle:
		{
			if (UEnum* EnumPtr = FindFirstObject<UEnum>(TEXT("EBottleStyle")))
			{
				FString Value = EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(Quota.StyleTarget)).ToString();
				return FString::Printf(TEXT("Bottle Style: %s"), *Value);
			}
			break;
		}
	case EWCOSortingMode::None:
	default:
		return TEXT("Any Wine");
	}
	
	return TEXT("Unknown");
}

void AWCOShelfBase::Highlight() {}

void AWCOShelfBase::Unhighlight() {}

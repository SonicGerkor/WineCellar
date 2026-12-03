// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOShelfBase.h"
#include "WCOSlotComponent.h"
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

AWCOShelfBase::AWCOShelfBase()
{
	PrimaryActorTick.bCanEverTick = false;

	ShelfMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShelfMesh"));
	RootComponent = ShelfMesh;
	
	CategoryLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CategoryLabel"));
	CategoryLabel->SetupAttachment(RootComponent);
	CategoryLabel->SetHorizontalAlignment(EHTA_Center);
	CategoryLabel->SetTextRenderColor(FColor::Black);
}

void AWCOShelfBase::BeginPlay()
{
	Super::BeginPlay();
	GetComponents<UWCOSlotComponent>(ShelfSlots);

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
	
	UpdateVisualSticker();
}

void AWCOShelfBase::UpdateVisualSticker()
{
	if (CategoryLabel)
	{
		// Since a shelf can have multiple Quotas (e.g. 10 Malbec + 10 Cabernet),
		// we set a generic text for now. You can customize this to read ActiveQuotas[0] later!
		CategoryLabel->SetText(FText::FromString(TEXT("Wine Storage")));
	}
}

bool AWCOShelfBase::BottleMatchesQuota(const FWineData& BottleData, const FWCOCategoryQuota& Quota)
{
	return true;
	// Check only the variable that matters for the active game mode!
	// switch (ActiveMode)
	// {
	// 	case EWCOSortingMode::PerGrape:
	// 		return BottleData.GrapeType == Quota.GrapeTarget;
	// 		
	// 	case EWCOSortingMode::PerRegion:
	// 		return BottleData.Region == Quota.RegionTarget;
	// 		
	// 	case EWCOSortingMode::PerBottle:
	// 		return BottleData.BottleStyle == Quota.StyleTarget;
	// 		
	// 	case EWCOSortingMode::None:
	// 	default:
	// 		return true;
	// }
}

void AWCOShelfBase::Interact(AWCOCharacter* Interactor)
{
	// 1. Safety check
	if (!Interactor) return;

	// 2. Fetch the top bottle from the character's new array system
	AWCOBottleBase* BottleToPlace = Interactor->GetNextBottleToPlace();

	// 3. Only proceed if they are actually holding something
	if (BottleToPlace != nullptr)
	{
		UWCOSlotComponent* TargetSlot = nullptr;
		float ClosestDistSq = MAX_flt;
		const FVector SearchOrigin = Interactor->GetFirstPersonCameraComponent()->GetComponentLocation();
		const float MaxInteractDistSq = 40000.f;

		for (UWCOSlotComponent* Slot : ShelfSlots)
		{
			if (Slot)
			{
				const float DistSq = FVector::DistSquared(SearchOrigin, Slot->GetComponentLocation());
			
				// Now: 8676 < MAX_flt (TRUE) && 8676 < 40000.f (TRUE)
				if (DistSq < ClosestDistSq && DistSq < MaxInteractDistSq) 
				{
					ClosestDistSq = DistSq;
					TargetSlot = Slot;
				}
			}
		}

		if (TargetSlot)
		{
			// 4. Evaluate rules BEFORE placing using the fetched bottle
			const bool bHasPhysicalRoom = !TargetSlot->IsFull();
			const bool bMatchesQuota = CanAcceptBottle(BottleToPlace->GetBottleData());

			if (bHasPhysicalRoom && bMatchesQuota)
			{
				// SUCCESS! 
				TargetSlot->ShowFeedback(true); // Glow Green

				// Snap into the grid position
				const FTransform GridTransform = TargetSlot->GetNextBottleTransform();
				
				BottleToPlace->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
				BottleToPlace->AttachToComponent(TargetSlot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
				BottleToPlace->SetActorRelativeTransform(GridTransform);
				BottleToPlace->BottleMesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

				// Update states
				TargetSlot->StoredBottles.Add(BottleToPlace);
				
				// Tell the character to pop this specific bottle from their array
				Interactor->RemovePlacedBottle(BottleToPlace);

				// XP Logic
				if (UWCOSkillComponent* SkillComp = Interactor->FindComponentByClass<UWCOSkillComponent>())
				{
					SkillComp->AddXP(20); 
				}

				EvaluateShelfCompletion(Interactor);
			}
			else
			{
				// FAILURE (Shelf is physically full, or quota rejected it)
				TargetSlot->ShowFeedback(false); // Glow Red
				
				// Optional: Play a "thud" or error sound cue here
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

bool AWCOShelfBase::CanAcceptBottle(const FWineData& BottleData)
{
	for (const FWCOCategoryQuota& Quota : ActiveQuotas)
	{
		if (BottleMatchesQuota(BottleData, Quota))
		{
			int32 CurrentCount = 0;
			for (const UWCOSlotComponent* Slot : ShelfSlots)
			{
				// Loop through all bottles on this specific plank
				for (const AWCOBottleBase* Bottle : Slot->StoredBottles)
				{
					if (BottleMatchesQuota(Bottle->GetBottleData(), Quota))
					{
						CurrentCount++;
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
	// 1. Exploit prevention: If they already got the big bonus, don't calculate again
	if (bHasAwardedCompletionXP) return; 

	bool bIsComplete = true;

	if (ActiveQuotas.Num() > 0)
	{
		// 2. Check if every single quota target has been met
		for (const FWCOCategoryQuota& Quota : ActiveQuotas)
		{
			int32 CurrentCount = 0;
			
			for (const UWCOSlotComponent* Slot : ShelfSlots)
			{
				for (const AWCOBottleBase* Bottle : Slot->StoredBottles)
				{
					if (BottleMatchesQuota(Bottle->GetBottleData(), Quota))
					{
						CurrentCount++;
					}
				}
			}

			// If even one quota falls short, the shelf is not complete
			if (CurrentCount < Quota.TargetAmount)
			{
				bIsComplete = false;
				break;
			}
		}
	}
	else
	{
		// 3. Fallback: If this is a Sandbox shelf with no quotas, check if it is physically full
		for (const UWCOSlotComponent* Slot : ShelfSlots)
		{
			if (!Slot->IsFull())
			{
				bIsComplete = false;
				break; 
			}
		}
	}

	// 4. Reward the player!
	if (bIsComplete)
	{
		bHasAwardedCompletionXP = true; // Lock the shelf from giving this bonus again

		if (UWCOSkillComponent* SkillComp = Interactor->FindComponentByClass<UWCOSkillComponent>())
		{
			SkillComp->AddXP(500);
			UE_LOG(LogTemp, Warning, TEXT("Shelf Completed! Awarded 500 Bonus XP."));
		}

		// Optional: Play a "Success" sound effect or particle burst here!
	}
	
	if (UWCOGameInstance* GI = Cast<UWCOGameInstance>(GetGameInstance()))
	{
		GI->AutosaveGame();
	}
}

void AWCOShelfBase::Highlight() {}

void AWCOShelfBase::Unhighlight() {}

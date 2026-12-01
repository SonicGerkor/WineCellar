// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOShelfBase.h"
#include "WCOSlotComponent.h"
#include "WCOTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "WineCellar/Character/WCOCharacter.h"
#include "WineCellar/Game/WCOGameModeBase.h"
#include "WineCellar/Skills/WCOSkillComponent.h"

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
	if (AWCOGameModeBase* CurrentGM = Cast<AWCOGameModeBase>(UGameplayStatics::GetGameMode(this)))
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
	// Check only the variable that matters for the active game mode!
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
	if (Interactor && Interactor->GetHeldBottle() != nullptr)
	{
		UWCOSlotComponent* TargetSlot = nullptr;
		float ClosestDistSq = MAX_flt;
		const FVector SearchOrigin = Interactor->GetFirstPersonCameraComponent()->GetComponentLocation();

		// Find the plank the player is looking at
		for (UWCOSlotComponent* Slot : ShelfSlots)
		{
			if (Slot) 
			{
				const float DistSq = FVector::DistSquared(SearchOrigin, Slot->GetComponentLocation());
				if (DistSq < ClosestDistSq && DistSq < 2500.f)
				{
					ClosestDistSq = DistSq;
					TargetSlot = Slot;
				}
			}
		}

		if (TargetSlot)
		{
			AWCOBottleBase* BottleToPlace = Interactor->GetHeldBottle();

			// 1. Evaluate rules BEFORE placing
			const bool bHasPhysicalRoom = !TargetSlot->IsFull();
			const bool bMatchesQuota = CanAcceptBottle(BottleToPlace->GetBottleData());

			if (bHasPhysicalRoom && bMatchesQuota)
			{
				// SUCCESS! 
				TargetSlot->ShowFeedback(true); // Glow Green

				// Snap into the grid position
				const FTransform GridTransform = TargetSlot->GetNextBottleTransform();
				
				BottleToPlace->BottleMesh->AttachToComponent(TargetSlot, FAttachmentTransformRules::KeepRelativeTransform);
				BottleToPlace->SetActorRelativeTransform(GridTransform);
				BottleToPlace->BottleMesh->SetCollisionProfileName(TEXT("BlockAll"));

				// Update states
				TargetSlot->StoredBottles.Add(BottleToPlace);
				Interactor->SetHeldBottle(nullptr);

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
				TargetSlot->ShowFeedback(false);
				// Optional: Play an error sound here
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
}

void AWCOShelfBase::Highlight() {}

void AWCOShelfBase::Unhighlight() {}

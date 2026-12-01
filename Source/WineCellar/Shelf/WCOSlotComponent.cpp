// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSlotComponent.h"

UWCOSlotComponent::UWCOSlotComponent()
{
	InitBoxExtent(FVector(10.0f, 50.0f, 10.0f)); // Made it wider to represent a whole plank
	UBoxComponent::SetCollisionProfileName(TEXT("BlockAllDynamic"));
	ShapeColor = FColor::Orange;

	// Create the visual plane for the glow
	HighlightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HighlightMesh"));
	HighlightMesh->SetupAttachment(this);
	HighlightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Visual only
	HighlightMesh->SetVisibility(false); // Hidden by default
}

void UWCOSlotComponent::BeginPlay()
{
	Super::BeginPlay();

	// Create a dynamic material so we can change its color to Red or Green at runtime
	if (HighlightMesh->GetMaterial(0))
	{
		HighlightMID = HighlightMesh->CreateAndSetMaterialInstanceDynamic(0);
	}
}

bool UWCOSlotComponent::IsFull() const
{
	return StoredBottles.Num() >= MaxCapacity;
}

FTransform UWCOSlotComponent::GetNextBottleTransform() const
{
	// Math: Start Position + (Spacing * Number of bottles already placed)
	const FVector NextLocation = StartOffset + (Spacing * StoredBottles.Num());
	
	return FTransform(DefaultBottleRotation, NextLocation);
}

void UWCOSlotComponent::ShowFeedback(bool bSuccess)
{
	if (HighlightMID && HighlightMesh)
	{
		// Set color (Green for success, Red for failure)
		const FLinearColor FeedbackColor = bSuccess ? FLinearColor::Green : FLinearColor::Red;
		HighlightMID->SetVectorParameterValue(TEXT("Color"), FeedbackColor);

		HighlightMesh->SetVisibility(true);

		// Hide it again after 1 second
		GetWorld()->GetTimerManager().SetTimer(FeedbackTimerHandle, this, &UWCOSlotComponent::HideFeedback, 1.0f, false);
	}
}

void UWCOSlotComponent::HideFeedback()
{
	if (HighlightMesh)
	{
		HighlightMesh->SetVisibility(false);
	}
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "WineCellar/Actors/WCOBottleBase.h"
#include "WineCellar/Controller/WCOPlayerController.h"
#include "WineCellar/Skills/WCOSkillComponent.h"

AWCOCharacter::AWCOCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	TargetCameraZ = StandingCameraZ;
	bIsCrouched = false;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Create a CameraComponent	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	// Create a scene component to act as the attachment point for grabbed bottles
	HeldItemLocation = CreateDefaultSubobject<USceneComponent>(TEXT("HeldItemLocation"));
	HeldItemLocation->SetupAttachment(FirstPersonCameraComponent);
	HeldItemLocation->SetRelativeLocation(FVector(50.0f, 20.0f, -15.0f));
	
	SkillComponent = CreateDefaultSubobject<UWCOSkillComponent>(TEXT("SkillComponent"));
	
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->GetNavAgentPropertiesRef().bCanCrouch = true;
		MoveComp->SetCrouchedHalfHeight(30.0f); // Default is 40.0f; tweak to taste for first-person eye height
	}

	HeldBottles.Empty();
}

void AWCOCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void AWCOCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	PerformInteractionTrace();
	
	TargetCameraZ = bIsCrouched ? CrouchingCameraZ : StandingCameraZ;
	if (GetFirstPersonCameraComponent())
	{
		// Get the current local location of the camera
		FVector CameraLoc = GetFirstPersonCameraComponent()->GetRelativeLocation();
		
		// Smoothly slide the Z value toward the target
		CameraLoc.Z = FMath::FInterpTo(CameraLoc.Z, TargetCameraZ, DeltaSeconds, CrouchInterpSpeed);
		
		// Apply the new smooth location
		GetFirstPersonCameraComponent()->SetRelativeLocation(CameraLoc);
	}
}

void AWCOCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Moving
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWCOCharacter::Move);	
		}
		
		// Looking
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWCOCharacter::Look);			
		}
		
		// Interacting (Grab/Place)
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AWCOCharacter::Interact);	
		}
		
		// Jump
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
		
		// Crouch
		if (CrouchAction)
		{
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AWCOCharacter::StartCrouch);
		}
		
		// Skill Menu
		if (ToggleSkillMenuAction)
		{
			EnhancedInputComponent->BindAction(ToggleSkillMenuAction, ETriggerEvent::Started, this, &AWCOCharacter::OnToggleSkillMenuPressed);	
		}
	}
}

void AWCOCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		const float SpeedMultiplier = SkillComponent->GetModifierValue(ESkillModifierType::MovementSpeed);
		
		AddMovementInput(GetActorForwardVector(), MovementVector.Y * SpeedMultiplier);
		AddMovementInput(GetActorRightVector(), MovementVector.X * SpeedMultiplier);
	}
}

void AWCOCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// Add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AWCOCharacter::Interact()
{
	if (CurrentInteractable)
	{
		CurrentInteractable->Interact(this);
	}
}

void AWCOCharacter::OnToggleSkillMenuPressed()
{
	// Get the controller currently possessing this character
	if (AWCOPlayerController* PC = Cast<AWCOPlayerController>(GetController()))
	{
		// Tell the Player Controller to handle the UI logic
		PC->ToggleSkillMenu();
	}
}

void AWCOCharacter::StartCrouch()
{
	bIsCrouched ? UnCrouch() : Crouch();
}

void AWCOCharacter::PerformInteractionTrace()
{
	// 1. Define the Sweep geometry based on the GDD specs
	const FVector StartLocation = FirstPersonCameraComponent->GetComponentLocation();
	const FVector ForwardVector = FirstPersonCameraComponent->GetForwardVector();
	const FVector EndLocation = StartLocation + (ForwardVector * 250.f); // 250cm max reach
	const float SphereRadius = 15.f; // 15cm thick detection sphere

	FHitResult HitResult;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(this); // Ignore the player's own collision

	// 2. Perform the Sphere Sweep
	bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ECC_Visibility, // Trace against anything visible
		FCollisionShape::MakeSphere(SphereRadius),
		TraceParams
	);

	// 3. Process the Hit
	if (bHit && HitResult.GetActor())
	{
		// Try to cast the hit actor to our Interface
		IWCOInteractable* HitInteractable = Cast<IWCOInteractable>(HitResult.GetActor());

		if (HitInteractable) // Scenario A: We hit a valid bottle or crate
		{
			// If this is a NEW object we weren't looking at during the last frame
			if (HitInteractable != CurrentInteractable)
			{
				// 1. Turn off the outline on the old object (if there was one)
				if (CurrentInteractable)
				{
					CurrentInteractable->Unhighlight();
				}

				// 2. Turn on the outline for the new object
				HitInteractable->Highlight();

				// 3. Cache the pointer so the 'E' key knows what to pick up
				CurrentInteractable = HitInteractable;
			}
		}
		else // Scenario B: We hit a non-interactable object (like a wall or the wooden shelf)
		{
			if (CurrentInteractable)
			{
				CurrentInteractable->Unhighlight();
				CurrentInteractable = nullptr;
			}
		}
	}
	else // Scenario C: We hit absolutely nothing (looking into empty space)
	{
		if (CurrentInteractable)
		{
			CurrentInteractable->Unhighlight();
			CurrentInteractable = nullptr;
		}
	}
}

int32 AWCOCharacter::GetMaxCarryCapacity() const
{
	if (SkillComponent)
	{
		const int32 WGLevel = SkillComponent->GetSkillLevel(TEXT("WhiteGloves"));
		
		// Example scaling: Level 0 = 1 bottle, Level 1 = 3, Level 2 = 5, Level 3 = 8
		if (WGLevel == 1) return 3;
		if (WGLevel == 2) return 5;
		if (WGLevel >= 3) return 8; 
	}
	
	return 1; // Default if they haven't bought the skill yet
}

bool AWCOCharacter::CanCarryMore() const
{
	return HeldBottles.Num() < GetMaxCarryCapacity();
}

AWCOBottleBase* AWCOCharacter::GetNextBottleToPlace() const
{
	if (HeldBottles.Num() > 0)
	{
		// LIFO (Last-In, First-Out): Return the most recently picked up bottle
		return HeldBottles.Last();
	}
	return nullptr;
}

void AWCOCharacter::PickUpBottle(AWCOBottleBase* Bottle)
{
	if (Bottle && CanCarryMore())
	{
		// 1. Hide the PREVIOUS bottle in our hand before picking up the new one
		if (AWCOBottleBase* PreviousTopBottle = GetNextBottleToPlace())
		{
			PreviousTopBottle->SetActorHiddenInGame(true);
		}

		// 2. Add the new bottle to the top of the stack
		HeldBottles.Add(Bottle);

		// 3. Keep the NEW bottle visible, but disable its collision so it doesn't block the camera
		Bottle->SetActorHiddenInGame(false);
		Bottle->BottleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		
		// 4. Attach it to your character (Adjust this if you previously used a specific hand socket!)
		if (UCameraComponent* PlayerCamera = GetFirstPersonCameraComponent())
		{
			Bottle->AttachToComponent(PlayerCamera, FAttachmentTransformRules::KeepRelativeTransform);
			
			// Optional: Force it to a nice position in front of the camera
			// Bottle->SetActorRelativeLocation(FVector(40.f, 20.f, -20.f));
			// Bottle->SetActorRelativeRotation(FRotator(0.f, 0.f, 0.f));
		}

		// 5. Update UI
		OnInventoryChanged.Broadcast(HeldBottles.Num(), GetMaxCarryCapacity(), HeldBottles);
	}
}

void AWCOCharacter::RemovePlacedBottle(AWCOBottleBase* Bottle)
{
	if (HeldBottles.Contains(Bottle))
	{
		// 1. Remove the placed bottle from the array
		HeldBottles.Remove(Bottle);

		// The shelf already handles detaching and making this placed bottle visible!

		// 2. If we are still holding other bottles, make the NEXT one visible in our hands!
		if (AWCOBottleBase* NextTopBottle = GetNextBottleToPlace())
		{
			NextTopBottle->SetActorHiddenInGame(false);
		}

		// 3. Update UI
		OnInventoryChanged.Broadcast(HeldBottles.Num(), GetMaxCarryCapacity(), HeldBottles);
	}
}

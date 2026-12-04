// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "WCOCharacter.generated.h"

class AWCOBottleBase;
class UCameraComponent;
class USceneComponent;
class UInputMappingContext;
class UInputAction;
class AActor;
class IWCOInteractable;
class UWCOSkillComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInventoryChangedSignature, int32, CurrentHeld, int32, MaxCapacity, const TArray<AWCOBottleBase*>&, HeldItems);

UCLASS(config=Game)
class WINECELLAR_API AWCOCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	
	AWCOCharacter();
	
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaSeconds) override;
	
	// Fires whenever we pick up or place a bottle
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChangedSignature OnInventoryChanged;

	// Checks the White Gloves skill to determine how many we can hold
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetMaxCarryCapacity() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool CanCarryMore() const;

	// Grabs the bottle at the top of the stack (the last one picked up)
	UFUNCTION(BlueprintPure, Category = "Inventory")
	AWCOBottleBase* GetNextBottleToPlace() const;

	// Called when clicking a bottle in the world
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void PickUpBottle(AWCOBottleBase* Bottle);

	// Called by the Shelf when placement is successful
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void RemovePlacedBottle(AWCOBottleBase* Bottle);
	
	FORCEINLINE UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }
	
	FORCEINLINE UWCOSkillComponent* GetSkillComponent() const { return SkillComponent; }

protected:
	
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void OnToggleSkillMenuPressed();
	void StartCrouch();
	
	IWCOInteractable* CurrentInteractable = nullptr;
	
	// The camera's original resting height when standing
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float StandingCameraZ = 64.0f;

	// The camera's target height when crouching
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CrouchingCameraZ = 28.0f;

	// How fast the camera interpolates between standing and crouching
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CrouchInterpSpeed = 10.0f;

private:
	
	void PerformInteractionTrace();
	
	// -- Components --
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	// The spatial socket where grabbed bottles will attach
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	USceneComponent* HeldItemLocation;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skills", meta = (AllowPrivateAccess = "true"))
	UWCOSkillComponent* SkillComponent;

	// -- Enhanced Input Assets --
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* InteractAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* CrouchAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	UInputAction* ToggleSkillMenuAction;
	
	// Replaces the old single 'HeldBottle' pointer
	UPROPERTY()
	TArray<AWCOBottleBase*> HeldBottles;
    
	// Configurable trace distance for grabbing/placing
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	float InteractionDistance = 250.0f;
	
	// Tracks where the camera wants to be on any given frame
	float TargetCameraZ;
};

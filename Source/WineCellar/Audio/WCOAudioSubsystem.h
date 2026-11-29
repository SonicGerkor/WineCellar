// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WCOAudioSubsystem.generated.h"

class USoundSubmix;

UCLASS()
class WINECELLAR_API UWCOAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	
	// Caches the Submix assets assigned by the UI so we can control them globally
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void InitializeSubmixes(USoundSubmix* InMusicSubmix, USoundSubmix* InFXSubmix);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void SetMusicVolume(const float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void SetFXVolume(const float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Audio")
	float GetMusicVolume() const { return CurrentMusicVolume; }

	UFUNCTION(BlueprintPure, Category = "Audio")
	float GetFXVolume() const { return CurrentFXVolume; }

private:
	
	UPROPERTY()
	USoundSubmix* MusicSubmix;

	UPROPERTY()
	USoundSubmix* FXSubmix;

	float CurrentMusicVolume = 1.0f;
	float CurrentFXVolume = 1.0f;
};

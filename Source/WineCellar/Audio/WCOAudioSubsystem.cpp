// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOAudioSubsystem.h"
#include "Sound/SoundSubmix.h"

void UWCOAudioSubsystem::InitializeSubmixes(USoundSubmix* InMusicSubmix, USoundSubmix* InFXSubmix)
{
	MusicSubmix = InMusicSubmix;
	FXSubmix = InFXSubmix;
}

void UWCOAudioSubsystem::SetMusicVolume(const float NewVolume)
{
	CurrentMusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	
	if (MusicSubmix)
	{
		MusicSubmix->SetSubmixOutputVolume(GetWorld(), CurrentMusicVolume);
	}
}

void UWCOAudioSubsystem::SetFXVolume(const float NewVolume)
{
	CurrentFXVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	
	if (FXSubmix)
	{
		FXSubmix->SetSubmixOutputVolume(GetWorld(), CurrentFXVolume);
	}
}

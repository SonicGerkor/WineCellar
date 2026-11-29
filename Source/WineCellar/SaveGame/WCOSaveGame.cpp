// Fill out your copyright notice in the Description page of Project Settings.

#include "WCOSaveGame.h"

UWCOSaveGame::UWCOSaveGame()
{
	SaveSlotName = TEXT("Empty Cellar");
	SommelierRank = 1;
	LastSaveTime = FDateTime::Now();
	
	MasterMusicVolume = 1.0f;
	MasterFXVolume = 1.0f;
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "NPCCharacter.h"

// Sets default values
ANPCCharacter::ANPCCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

}

void ANPCCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

bool ANPCCharacter::IsTargetable_Implementation()
{
	return (!bIsNeutralized && !bIsTargetingDisabled);
}


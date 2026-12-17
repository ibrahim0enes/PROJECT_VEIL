// Fill out your copyright notice in the Description page of Project Settings.


#include "NPCCharacter.h"

// Sets default values
ANPCCharacter::ANPCCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
}

void ANPCCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

bool ANPCCharacter::IsTargetable_Implementation()
{
	return (!bIsNeutralized && !bIsTargetingDisabled);
}

UAbilitySystemComponent* ANPCCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}


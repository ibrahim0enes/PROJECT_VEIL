// Fill out your copyright notice in the Description page of Project Settings.

#include "NPCCharacter.h"
#include "VeilGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogNPC, Log, All);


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
		NeutralizedTagHandle = AbilitySystemComponent->RegisterGameplayTagEvent(VeilTags::State_Neutralized, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ANPCCharacter::OnNeutralizedTagChanged);
		
		// Initial sync: tag may already be present
		if (IsNeutralized())
		{
			HandleNeutralized();
		}
	}
}

void ANPCCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->UnregisterGameplayTagEvent(NeutralizedTagHandle, VeilTags::State_Neutralized, EGameplayTagEventType::NewOrRemoved);
		NeutralizedTagHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

bool ANPCCharacter::IsTargetable_Implementation()
{
	return !IsNeutralized() && !bIsTargetingDisabled;
}

UAbilitySystemComponent* ANPCCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

bool ANPCCharacter::IsNeutralized() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(VeilTags::State_Neutralized);
}

void ANPCCharacter::OnNeutralizedTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		HandleNeutralized();
	}
	else
	{
		UE_LOG(LogNPC, Warning, TEXT("%s: Neutralized tag removed; revival not supported"), *GetName());
	}
}

void ANPCCharacter::HandleNeutralized()
{
	UE_LOG(LogNPC, Log, TEXT("%s neutralized"), *GetName());
	
	//1.AI
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Neutralized"));
		}
	}
	// 2. Movement
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	
	// 3. Capsule
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	
	// 4. Ragdoll
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetSimulatePhysics(true);
	}
	
}

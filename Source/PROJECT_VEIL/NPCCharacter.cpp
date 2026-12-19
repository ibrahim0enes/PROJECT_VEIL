// Fill out your copyright notice in the Description page of Project Settings.

#include "NPCCharacter.h"
#include "VeilGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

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
	if (HitReactionMontage && GetMesh())
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			FOnMontageBlendingOutStarted* Delegate = AnimInstance->Montage_GetBlendingOutDelegate(HitReactionMontage);
			if (Delegate && Delegate->IsBoundToObject(this))
			{
				Delegate->Unbind();
			}
		}
	}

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
	
	// 4. Keep the reaction readable during Focus without speeding up the ragdoll.
	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (HitReactionMontage && AnimInstance)
	{
		const float GlobalDilation = UGameplayStatics::GetGlobalTimeDilation(this);
		const float ReactionRate = 1.f / FMath::Max(GlobalDilation, KINDA_SMALL_NUMBER);
		if (AnimInstance->Montage_Play(HitReactionMontage, ReactionRate) > 0.f)
		{
			FOnMontageBlendingOutStarted OnBlendOut;
			OnBlendOut.BindUObject(this, &ANPCCharacter::OnHitReactionBlendingOut);
			AnimInstance->Montage_SetBlendingOutDelegate(OnBlendOut, HitReactionMontage);
			UE_LOG(LogNPC, Verbose, TEXT("%s playing hit reaction %s"), *GetName(), *GetNameSafe(HitReactionMontage));
			return;
		}
		UE_LOG(LogNPC, Warning, TEXT("%s could not play hit reaction"), *GetName());
	}

	StartRagdoll();
}

void ANPCCharacter::OnHitReactionBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// Take over before the pose blends back to idle, including on interruption.
	UE_LOG(LogNPC, Verbose, TEXT("%s hit reaction blending out (interrupted: %d)"), *GetName(), bInterrupted);
	StartRagdoll();
}

void ANPCCharacter::StartRagdoll()
{
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetSimulatePhysics(true);
		UE_LOG(LogNPC, Verbose, TEXT("%s ragdoll started"), *GetName());
	}
}

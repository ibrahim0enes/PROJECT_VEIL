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
#include "Physics/Experimental/PhysInterface_Chaos.h"
#include "PhysicsEngine/BodyInstance.h"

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
			FOnMontageEnded* Delegate = AnimInstance->Montage_GetEndedDelegate(HitReactionMontage);
			if (Delegate && Delegate->IsBoundToObject(this))
			{
				Delegate->Unbind();
			}
		}
	}

	RestoreReactionClock();
	if (EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::RemovedFromWorld)
	{
		OnReactionFinished.Broadcast();
	}
	OnReactionFinished.Clear();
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
		// Compensate the entire pose, including montage blends, just like the attacker.
		PreviousDilation = CustomTimeDilation;
		CustomTimeDilation = 1.f / FMath::Max(GlobalDilation, KINDA_SMALL_NUMBER);
		if (AnimInstance->Montage_Play(HitReactionMontage) > 0.f)
		{
			FOnMontageEnded OnEnded;
			OnEnded.BindUObject(this, &ANPCCharacter::OnHitReactionEnded);
			AnimInstance->Montage_SetEndDelegate(OnEnded, HitReactionMontage);
			UE_LOG(LogNPC, Verbose, TEXT("%s playing hit reaction %s"), *GetName(), *GetNameSafe(HitReactionMontage));
			return;
		}
		UE_LOG(LogNPC, Warning, TEXT("%s could not play hit reaction"), *GetName());
	}

	StartRagdoll();
}

void ANPCCharacter::OnHitReactionEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != HitReactionMontage || IsActorBeingDestroyed())
	{
		return;
	}
	UE_LOG(LogNPC, Verbose, TEXT("%s hit reaction ended (interrupted: %d)"), *GetName(), bInterrupted);
	StartRagdoll(!bInterrupted);
}

void ANPCCharacter::RestoreReactionClock()
{
	if (PreviousDilation.IsSet())
	{
		CustomTimeDilation = PreviousDilation.GetValue();
		PreviousDilation.Reset();
	}
}

void ANPCCharacter::StartRagdoll(bool bUseLastReactionPose)
{
	RestoreReactionClock();
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		// MontageEnded runs after the slot has returned to locomotion. The clip
		// holds its last keys so the previous evaluated pose is still on the floor.
		if (bUseLastReactionPose && MeshComp->GetPreviousComponentTransformsArray().Num() == MeshComp->GetNumComponentSpaceTransforms())
		{
			// Copy before switching buffers. Publish the held pose for this frame
			// as well as the physics handoff to avoid one visible frame of idle.
			const TArray<FTransform> FinalPose = MeshComp->GetPreviousComponentTransformsArray();
			const bool bDoubleBuffered = &MeshComp->GetEditableComponentSpaceTransforms() != &MeshComp->GetComponentSpaceTransforms();
			MeshComp->SetComponentSpaceTransformsDoubleBuffering(false);
			MeshComp->GetEditableComponentSpaceTransforms() = FinalPose;
			MeshComp->SetComponentSpaceTransformsDoubleBuffering(bDoubleBuffered);
			if (bDoubleBuffered)
			{
				MeshComp->GetEditableComponentSpaceTransforms() = FinalPose;
			}
		}
		MeshComp->UpdateKinematicBonesToAnim(MeshComp->GetComponentSpaceTransforms(),
			ETeleportType::TeleportPhysics, false, EAllowKinematicDeferral::DisallowDeferral);

		const float FloorZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const bool bLowPose = MeshComp->DoesSocketExist(TEXT("pelvis"))
			&& MeshComp->GetSocketLocation(TEXT("pelvis")).Z - FloorZ < 30.f;
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetSimulatePhysics(true);
		// The compensated animation moved ten times faster than Chaos world time.
		// Keep its final pose without launching the bodies at those kinematic speeds.
		MeshComp->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
		MeshComp->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		// The collapse already ends at floor level. Limit the solver's corrective
		// motion on these bodies only, especially at very small world time steps.
		MeshComp->ForEachBodyBelow(NAME_None, true, false, [bLowPose](FBodyInstance* Body)
		{
			if (Body && Body->IsValidBodyInstance())
			{
				if (bLowPose)
				{
					Body->LinearDamping = 8.f;
					Body->AngularDamping = 7.f;
					Body->UpdateDampingProperties();
				}
				FPhysicsCommand::ExecuteWrite(Body->GetPhysicsActor(), [bLowPose](const FPhysicsActorHandle& Handle)
				{
					FPhysicsInterface::SetMaxLinearVelocity_AssumesLocked(Handle, bLowPose ? 60.f : 160.f); // cm/s
					FPhysicsInterface::SetMaxAngularVelocity_AssumesLocked(Handle, bLowPose ? 2.5f : 6.f); // radians/s
					FPhysicsInterface::SetMaxDepenetrationVelocity_AssumesLocked(Handle, 25.f);
				});
			}
		});
		UE_LOG(LogNPC, Verbose, TEXT("%s ragdoll started"), *GetName());
	}
	OnReactionFinished.Broadcast();
}

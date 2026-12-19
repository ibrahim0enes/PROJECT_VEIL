// Fill out your copyright notice in the Description page of Project Settings.

#include "GA_FocusExecution.h"
#include "VeilGameplayTags.h"
#include "TargetingComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Targetable.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "ExecutionCameraComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogFocusExecution, Log, All);

UGA_FocusExecution::UGA_FocusExecution()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
	
	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(VeilTags::Ability_FocusExecution);
	ActivationRequiredTags.AddTag(VeilTags::State_Focus);
	SetAssetTags(AssetTagContainer);
	
	ActivationOwnedTags.AddTag(VeilTags::State_Executing);
	CancelAbilitiesWithTag.AddTag(VeilTags::Ability_Focus);
	
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = VeilTags::Event_Focus_Execute;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

void UGA_FocusExecution::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle,ActorInfo,ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);		
		return;
	}
	
	if (!BuildTargetQueue())
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Execution: no valid targets"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	UE_LOG(LogFocusExecution, Log, TEXT("Execution activated, %d targets"), TargetQueue.Num());
	
	// Found once here, not per target. Optional: execution still works without it
	ExecutionCamera = GetAvatarActorFromActorInfo()->FindComponentByClass<UExecutionCameraComponent>();
	if (!ExecutionCamera.IsValid())
	{
		UE_LOG(LogFocusExecution, Verbose, TEXT("No ExecutionCamera on avatar, executing without camera framing"));
	}
	
	// Listeners first: the first target may already wait for the camera
	StartListeningForHits();
	StartListeningForCamera();
	CurrentTargetIndex = INDEX_NONE;
	ProcessNextTarget();
}

void UGA_FocusExecution::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                    const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UE_LOG(LogFocusExecution, Display, TEXT("Execution ended, Cancelled: %s"), bWasCancelled ? TEXT("true") : TEXT("false"));
	TargetQueue.Reset();
	CurrentTargetIndex = INDEX_NONE;
	CurrentTarget.Reset();
	ExecutionCamera.Reset();
	bAwaitingCamera = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UGA_FocusExecution::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	
	if (!AttackMontage)
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("AttackMontage not set"));
		return false;
	}
	
	if (!NeutralizeEffect)
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("NeutralizeEffect not set"));
		return false;
	}
	
	if (!ActorInfo)
	{
		return false;
	}

	const UTargetingComponent* Targeting = FindTargetingComponent(ActorInfo->AvatarActor.Get());
	if (!Targeting)
	{
		return false;
	}

	if (Targeting->GetSelectedTargets().IsEmpty())
	{
		return false;
	}

	return true;
}


UTargetingComponent* UGA_FocusExecution::FindTargetingComponent(const AActor* Avatar)
{
	return Avatar ? Avatar->FindComponentByClass<UTargetingComponent>() : nullptr;
}

bool UGA_FocusExecution::BuildTargetQueue()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UTargetingComponent* Targeting = FindTargetingComponent(Avatar);
	if (!Avatar || !Targeting)
	{
		return false;
	}
	
	for (AActor* Target : Targeting->GetSelectedTargets())
	{
		if (IsValid(Target))
		{
			TargetQueue.Add(Target);
		}
	}
	
	const FVector StartLocation = Avatar->GetActorLocation();
	TargetQueue.Sort([StartLocation](const TWeakObjectPtr<AActor>& A, const TWeakObjectPtr<AActor>& B)
	{
		return FVector::DistSquared(StartLocation, A->GetActorLocation()) < FVector::DistSquared(StartLocation, B->GetActorLocation());
	});

	Targeting->ClearSelection();
	for (int32 i = 0; i < TargetQueue.Num(); ++i)
	{
		const AActor* Target = TargetQueue[i].Get();
		UE_LOG(LogFocusExecution, Log, TEXT("%d. %s (%.0f)"), i + 1, *GetNameSafe(Target), FVector::Dist(StartLocation, Target->GetActorLocation()));
	}
	return !TargetQueue.IsEmpty();
}

void UGA_FocusExecution::ProcessNextTarget()
{
	AActor* Target = nullptr;
	while (true)
	{
		++CurrentTargetIndex;
		if (CurrentTargetIndex >= TargetQueue.Num())
		{
			UE_LOG(LogFocusExecution, Log, TEXT("Sequence complete"));
			EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
			return ;
		}
		Target = TargetQueue[CurrentTargetIndex].Get();
		if (ITargetable::IsActorTargetable(Target))		{
			break;
		}
		UE_LOG(LogFocusExecution, Log, TEXT("Skipping invalid target"));
	}
	CurrentTarget = Target;
	TeleportToTarget(Target);
	
	// After the teleport: FrameShot reads the new avatar location.
	// True = camera is traveling, attack waits for Event.Camera.Arrived.
	UExecutionCameraComponent* Camera = ExecutionCamera.Get();
	if (Camera && Camera->FrameShot(GetAvatarActorFromActorInfo(), Target))
	{
		bAwaitingCamera = true;
		return;
	}
	
	// No camera or hard cut: no arrival event will come, attack now
	PlayAttack();
}

void UGA_FocusExecution::PlayAttack()
{
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, AttackMontage, AttackPlayRate);
	MontageTask->OnBlendOut.AddDynamic(this, &UGA_FocusExecution::OnAttackBlendOut);
	MontageTask->OnInterrupted.AddDynamic(this, &UGA_FocusExecution::OnAttackInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &UGA_FocusExecution::OnAttackInterrupted);
	MontageTask->ReadyForActivation();
}

void UGA_FocusExecution::TeleportToTarget(AActor* Target)
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character || !Target)
	{
		return;
	}
	
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
	
	const FVector TargetLocation = Target->GetActorLocation();
	FVector Direction = (Character->GetActorLocation() - TargetLocation).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Target->GetActorForwardVector();
	}
	const FVector Destination = TargetLocation + Direction * AttackDistance;
	FRotator FacingRotation = (TargetLocation - Destination).Rotation();
	FacingRotation.Pitch = 0.f;
	FacingRotation.Roll = 0.f;
	
	Character->SetActorLocationAndRotation(Destination, FacingRotation, false, nullptr, ETeleportType::TeleportPhysics);
	UE_LOG(LogFocusExecution, Log, TEXT("Teleport to %s"), *GetNameSafe(Target));
}

void UGA_FocusExecution::StartListeningForHits()
{
	UAbilityTask_WaitGameplayEvent* HitTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, VeilTags::Event_Focus_Hit, nullptr, false, true);
	HitTask->EventReceived.AddDynamic(this, &UGA_FocusExecution::OnHitEventReceived);
	HitTask->ReadyForActivation();
}

void UGA_FocusExecution::StartListeningForCamera()
{
	UAbilityTask_WaitGameplayEvent* CameraTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, VeilTags::Event_Camera_Arrived, nullptr, false, true);
	CameraTask->EventReceived.AddDynamic(this, &UGA_FocusExecution::OnCameraArrived);
	CameraTask->ReadyForActivation();
}

void UGA_FocusExecution::ApplyNeutralizeEffect(AActor* Target)
{
	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	if (!TargetASC)
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("%s has no ASC"), *GetNameSafe(Target));
		return;
	}
	
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(NeutralizeEffect, GetAbilityLevel());
	if (!SourceASC || !SpecHandle.IsValid())
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Could not create Neutralize spec"));
		return;
	}
	
	const FActiveGameplayEffectHandle ActiveHandle = SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	if (ActiveHandle.WasSuccessfullyApplied())
	{
		UE_LOG(LogFocusExecution, Log, TEXT("Neutralize applied to %s"), *GetNameSafe(Target));
	}
	else
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Neutralize failed on %s"), *GetNameSafe(Target));
	}
	
}

void UGA_FocusExecution::OnAttackBlendOut()
{
	if (CurrentTarget.IsValid())
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Attack ended without hit event on %s. Check AnimNotify in montage."), *GetNameSafe(CurrentTarget.Get()));
	}
	CurrentTarget.Reset();
	
	UE_LOG(LogFocusExecution, Log, TEXT("Attack finished"));
	ProcessNextTarget();
}

void UGA_FocusExecution::OnAttackInterrupted()
{
	UE_LOG(LogFocusExecution, Warning, TEXT("Attack interrupted, aborting sequence"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UGA_FocusExecution::OnHitEventReceived(FGameplayEventData Payload)
{
	AActor* Target = CurrentTarget.Get();
	if (!Target)
	{
		UE_LOG(LogFocusExecution, Verbose, TEXT("Hit ignored (no current target)"));
		return;
	}
	UE_LOG(LogFocusExecution, Log, TEXT("Hit: %s"), *GetNameSafe(Target));
	CurrentTarget.Reset();
	ApplyNeutralizeEffect(Target);	
}

void UGA_FocusExecution::OnCameraArrived(FGameplayEventData Payload)
{
	// Use the ticket: ignore arrivals we did not ask for
	if (!bAwaitingCamera)
	{
		return;
	}
	bAwaitingCamera = false;
	
	UE_LOG(LogFocusExecution, Log, TEXT("Camera arrived, attacking %s"), *GetNameSafe(CurrentTarget.Get()));
	PlayAttack();
}

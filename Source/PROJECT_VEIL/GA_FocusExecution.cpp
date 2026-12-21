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
#include "NPCCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"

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
	StopBladeTrail();
	ReleaseTargetMovement();
	if (ANPCCharacter* NPC = ReactingNPC.Get())
	{
		NPC->OnReactionFinished.RemoveAll(this);
		NPC->RestoreReactionClock();
	}
	ReactingNPC.Reset();
	bAttackFinished = false;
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
		if (ITargetable::IsActorTargetable(Target) && TeleportToTarget(Target))
		{
			break;
		}
		UE_LOG(LogFocusExecution, Log, TEXT("Skipping invalid or unreachable target"));
	}
	CurrentTarget = Target;
	bAttackFinished = false;
	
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
	if (!ITargetable::IsActorTargetable(CurrentTarget.Get()))
	{
		ReleaseTargetMovement();
		CurrentTarget.Reset();
		ProcessNextTarget();
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, AttackMontage, AttackPlayRate);
	MontageTask->OnBlendOut.AddDynamic(this, &UGA_FocusExecution::OnAttackBlendOut);
	MontageTask->OnInterrupted.AddDynamic(this, &UGA_FocusExecution::OnAttackInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &UGA_FocusExecution::OnAttackInterrupted);
	StartBladeTrail();
	MontageTask->ReadyForActivation();
}

bool UGA_FocusExecution::TeleportToTarget(AActor* Target)
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character || !Target || !Character->GetWorld())
	{
		return false;
	}

	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Origin = Target->GetActorLocation();
	const FCollisionShape Shape = Capsule->GetCollisionShape();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(StealthPosition), false, Character);
	Query.AddIgnoredActor(Target);
	UWorld* World = Character->GetWorld();

	// Prefer directly behind. Keep the target's original yaw even at the edge of a platform.
	for (float Angle : {0.f, 30.f, -30.f, 55.f, -55.f})
	{
		const FRotator Facing(0.f, Target->GetActorRotation().Yaw + Angle, 0.f);
		const FVector Rear = Origin - Facing.Vector() * AttackDistance;
		FHitResult Floor;
		if (!World->LineTraceSingleByChannel(Floor, Rear, Rear - FVector(0, 0, HalfHeight + 30.f), ECC_Pawn, Query)
			|| !Character->GetCharacterMovement()->IsWalkable(Floor))
		{
			continue;
		}
		const FVector Destination = Floor.ImpactPoint + FVector(0, 0, HalfHeight + 2.f);
		if (FMath::Abs(Destination.Z - Origin.Z) > 18.f ||
			World->OverlapBlockingTestByProfile(Destination, FQuat::Identity, Capsule->GetCollisionProfileName(), Shape, Query))
		{
			continue;
		}

		const FVector Departure = Character->GetActorLocation();
		if (!Character->SetActorLocationAndRotation(Destination, Facing, false, nullptr, ETeleportType::TeleportPhysics))
		{
			return false;
		}
		Character->GetCharacterMovement()->StopMovementImmediately();
		const FVector LowerBody(0.f, 0.f, HalfHeight * 0.65f);
		SpawnBurst(ShiftEffect, Departure - LowerBody, FRotator::ZeroRotator);
		SpawnBurst(ShiftEffect, Destination - LowerBody, FRotator::ZeroRotator);
		// Hold the patrol only until impact. The GE owns permanent movement shutdown.
		if (ACharacter* Victim = Cast<ACharacter>(Target))
		{
			UCharacterMovementComponent* Movement = Victim->GetCharacterMovement();
			if (Movement && Movement->IsComponentTickEnabled())
			{
				HeldMovement = Movement;
				Movement->StopMovementImmediately();
				Movement->SetComponentTickEnabled(false);
			}
		}
		UE_LOG(LogFocusExecution, Log, TEXT("Teleport to %s (rear offset %.0f)"), *GetNameSafe(Target), Angle);
		return true;
	}
	return false;
}

void UGA_FocusExecution::SpawnBurst(UNiagaraSystem* Effect, const FVector& Location, const FRotator& Rotation) const
{
	if (!Effect)
	{
		return;
	}
	UNiagaraComponent* Burst = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetAvatarActorFromActorInfo(), Effect, Location, Rotation, FVector::OneVector, true, false, ENCPoolMethod::None, false);
	if (Burst)
	{
		// World bursts have no compensated attacker as their owner.
		Burst->SetCustomTimeDilation(1.f / FMath::Max(UGameplayStatics::GetGlobalTimeDilation(Burst), KINDA_SMALL_NUMBER));
		Burst->Activate(true);
	}
}

void UGA_FocusExecution::StartBladeTrail()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || !BladeTrailEffect)
	{
		return;
	}
	TInlineComponentArray<UStaticMeshComponent*> Meshes(Avatar);
	for (UStaticMeshComponent* Sword : Meshes)
	{
		if (Sword->GetFName() != TEXT("FocusSword"))
		{
			continue;
		}
		UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(BladeTrailEffect, Sword,
			NAME_None, FVector(0, 0, 78), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, false, ENCPoolMethod::None, false);
		if (Trail)
		{
			// Solo component tick already receives the attacker's compensated time.
			Trail->SetForceSolo(true);
			Trail->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.16f, 0.78f, 1.35f, 0.45f));
			BladeTrail = Trail;
			Trail->Activate(true);
		}
		break;
	}
}

void UGA_FocusExecution::StopBladeTrail()
{
	if (UNiagaraComponent* Trail = BladeTrail.Get())
	{
		Trail->DeactivateImmediate();
	}
	BladeTrail.Reset();
}

void UGA_FocusExecution::PlayImpact(AActor* Target)
{
	FVector Contact = Target->GetActorLocation();
	if (const ACharacter* Victim = Cast<ACharacter>(Target))
	{
		const USkeletalMeshComponent* VictimMesh = Victim->GetMesh();
		if (VictimMesh && VictimMesh->DoesSocketExist(TEXT("spine_03")))
		{
			Contact = VictimMesh->GetSocketLocation(TEXT("spine_03"));
		}
	}
	const FVector Back = -Target->GetActorForwardVector();
	SpawnBurst(ImpactEffect, Contact + Back * 16.f, Back.Rotation());
	if (UExecutionCameraComponent* Camera = ExecutionCamera.Get())
	{
		bool bFinalTarget = true;
		for (int32 Index = CurrentTargetIndex + 1; Index < TargetQueue.Num(); ++Index)
		{
			if (ITargetable::IsActorTargetable(TargetQueue[Index].Get()))
			{
				bFinalTarget = false;
				break;
			}
		}
		Camera->PlayImpact(bFinalTarget);
	}
}

void UGA_FocusExecution::ReleaseTargetMovement()
{
	if (UCharacterMovementComponent* Movement = HeldMovement.Get())
	{
		Movement->SetComponentTickEnabled(true);
	}
	HeldMovement.Reset();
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
		if (IsValid(Target))
		{
			PlayImpact(Target);
		}
		UE_LOG(LogFocusExecution, Log, TEXT("Neutralize applied to %s"), *GetNameSafe(Target));
	}
	else
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Neutralize failed on %s"), *GetNameSafe(Target));
	}
	
}

void UGA_FocusExecution::OnAttackBlendOut()
{
	StopBladeTrail();
	ReleaseTargetMovement();
	if (CurrentTarget.IsValid())
	{
		UE_LOG(LogFocusExecution, Warning, TEXT("Attack ended without hit event on %s. Check AnimNotify in montage."), *GetNameSafe(CurrentTarget.Get()));
	}
	CurrentTarget.Reset();
	
	bAttackFinished = true;
	if (!ReactingNPC.IsValid())
	{
		ProcessNextTarget();
	}
}

void UGA_FocusExecution::OnReactionFinished()
{
	if (ANPCCharacter* NPC = ReactingNPC.Get())
	{
		NPC->OnReactionFinished.RemoveAll(this);
	}
	ReactingNPC.Reset();
	if (bAttackFinished)
	{
		ProcessNextTarget();
	}
}

void UGA_FocusExecution::OnAttackInterrupted()
{
	UE_LOG(LogFocusExecution, Warning, TEXT("Attack interrupted, aborting sequence"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UGA_FocusExecution::OnHitEventReceived(FGameplayEventData Payload)
{
	StopBladeTrail();
	AActor* Target = CurrentTarget.Get();
	if (!Target)
	{
		UE_LOG(LogFocusExecution, Verbose, TEXT("Hit ignored (no current target)"));
		return;
	}
	UE_LOG(LogFocusExecution, Log, TEXT("Hit: %s"), *GetNameSafe(Target));
	CurrentTarget.Reset();
	ReleaseTargetMovement();
	if (!ITargetable::IsActorTargetable(Target))
	{
		return;
	}
	ApplyNeutralizeEffect(Target);
	// Instant ragdoll and non-NPC targets need no second completion event.
	ANPCCharacter* NPC = Cast<ANPCCharacter>(Target);
	if (IsValid(NPC) && NPC->IsReacting())
	{
		ReactingNPC = NPC;
		NPC->OnReactionFinished.AddUObject(this, &UGA_FocusExecution::OnReactionFinished);
	}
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

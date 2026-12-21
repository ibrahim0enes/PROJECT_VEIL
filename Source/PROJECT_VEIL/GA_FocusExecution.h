// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_FocusExecution.generated.h"

class UTargetingComponent;
class UAnimMontage;
class UGameplayEffect;
class UExecutionCameraComponent;
class ANPCCharacter;
class UCharacterMovementComponent;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * 
 */
UCLASS(Abstract)
class PROJECT_VEIL_API UGA_FocusExecution : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	UGA_FocusExecution();
	
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override ;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, 
		OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	/** Distance behind the target for the paired strike. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution", meta = (ClampMin = "0.0", Units = "cm"))
	float AttackDistance = 100.f;
	
	/** Attack played on each target. Assigned in the BP child. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution")
	TObjectPtr<UAnimMontage> AttackMontage = nullptr;
	
	/** Playback speed of AttackMontage. Higher = faster sequence. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution", meta = (ClampMin = "0.1"))
	float AttackPlayRate = 1.f;
	
	/** Effect applied to each target on hit. Assigned in the BP child (GE_Neutralize). */
	UPROPERTY(EditDefaultsOnly, Category = "Execution")
	TSubclassOf<UGameplayEffect> NeutralizeEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Execution|VFX")
	TObjectPtr<UNiagaraSystem> ShiftEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Execution|VFX")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Execution|VFX")
	TObjectPtr<UNiagaraSystem> BladeTrailEffect;

private:
	void SpawnBurst(UNiagaraSystem* Effect, const FVector& Location, const FRotator& Rotation) const;
	void StartBladeTrail();
	void StopBladeTrail();
	void PlayImpact(AActor* Target);
	TWeakObjectPtr<UNiagaraComponent> BladeTrail;

	/** Finds the TargetingComponent on the avatar. Static so const CanActivateAbility can use it. */
	static UTargetingComponent* FindTargetingComponent(const AActor* Avatar);
	
	/** Copies selection, sorts near to far, clears selection. Returns true if queue is not empty. */
	bool BuildTargetQueue();
	
	/** Targets to execute, nearest first. Weak: ability does not own NPCs. */
	TArray<TWeakObjectPtr<AActor>> TargetQueue;
	
	int32 CurrentTargetIndex = INDEX_NONE;
	
	/** Camera on the avatar. Found once at activation. Weak: the character owns it, not the ability. */
	TWeakObjectPtr<UExecutionCameraComponent> ExecutionCamera;
	
	/** Target being attacked right now. Cleared when hit (consumed), so one hit per target. */
	TWeakObjectPtr<AActor> CurrentTarget;
	
	/** Advances to the next valid target, or ends the ability if none left. */
	void ProcessNextTarget();
	
	/** Skip this target if the rear position is blocked or unsupported. */
	bool TeleportToTarget(AActor* Target);
	void ReleaseTargetMovement();
	TWeakObjectPtr<UCharacterMovementComponent> HeldMovement;

	/** Keep the world slowed until both halves of the paired action finish. */
	TWeakObjectPtr<ANPCCharacter> ReactingNPC;
	bool bAttackFinished = false;
	void OnReactionFinished();
	
	/** Plays the attack montage on the current target and binds its end events. */
	void PlayAttack();
	
	/** Starts a single hit listener for the whole sequence. */
	void StartListeningForHits();
	
	/** Starts a single camera arrival listener for the whole sequence. */
	void StartListeningForCamera();
	
	/** True while we wait for the camera to arrive at the current shot. Ticket: one arrival, one attack. */
	bool bAwaitingCamera = false;
	
	/** Applies NeutralizeEffect from our ASC to the target's ASC. */
	void ApplyNeutralizeEffect(AActor* Target);
	
	/** Attack is finishing normally: move to the next target. */
	UFUNCTION()
	void OnAttackBlendOut();
	
	/** Attack was interrupted or the ability was cancelled: end the sequence. */
	UFUNCTION()
	void OnAttackInterrupted();
	
	/** Impact frame of the attack: the current target is hit. */
	UFUNCTION()
	void OnHitEventReceived(FGameplayEventData Payload);
	
	/** Camera reached the shot: start the attack if we were waiting for it. */
	UFUNCTION()
	void OnCameraArrived(FGameplayEventData Payload);
	
};

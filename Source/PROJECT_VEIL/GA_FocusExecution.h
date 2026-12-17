// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_FocusExecution.generated.h"

class UTargetingComponent;
class UAnimMontage;
class UGameplayEffect;
class ACharacter;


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
	
	/** Distance in front of the target where the player lands. */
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
	
	/** Camera yaw offset from the facing direction on each cut. Positive = camera to the right. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution|Camera", meta = (ClampMin = "-180.0", ClampMax = "180.0", Units = "Degrees"))
	float ExecutionCameraYawOffset = 35.f;
	
	/** Camera pitch on each cut. Negative = looking down. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution|Camera", meta = (ClampMin = "-89.0", ClampMax = "89.0", Units = "Degrees"))
	float ExecutionCameraPitch = -15.f;

private:
	/** Finds the TargetingComponent on the avatar. Static so const CanActivateAbility can use it. */
	static UTargetingComponent* FindTargetingComponent(const AActor* Avatar);
	
	/** Copies selection, sorts near to far, clears selection. Returns true if queue is not empty. */
	bool BuildTargetQueue();
	
	/** Targets to execute, nearest first. Weak: ability does not own NPCs. */
	TArray<TWeakObjectPtr<AActor>> TargetQueue;
	
	int32 CurrentTargetIndex = INDEX_NONE;
	
	/** Target being attacked right now. Cleared when hit (consumed), so one hit per target. */
	TWeakObjectPtr<AActor> CurrentTarget;
	
	/** Advances to the next valid target, or ends the ability if none left. */
	void ProcessNextTarget();
	
	/** Places the avatar AttackDistance in front of Target, facing it. */
	void TeleportToTarget(AActor* Target);
	
	/** Hard cut: sets control rotation instantly. Day 10 presets go here. */
	void ApplyExecutionCamera(ACharacter* Character, float FacingYaw);
	
	/** Starts a single hit listener for the whole sequence. */
	void StartListeningForHits();
	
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
	
};

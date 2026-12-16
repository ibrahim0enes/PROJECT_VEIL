// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_FocusExecution.generated.h"

class UTargetingComponent;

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
	
private:
	/** Finds the TargetingComponent on the avatar. Static so const CanActivateAbility can use it. */
	static UTargetingComponent* FindTargetingComponent(const AActor* Avatar);
	
	/** Copies selection, sorts near to far, clears selection. Returns true if queue is not empty. */
	bool BuildTargetQueue();
	
	/** Targets to execute, nearest first. Weak: ability does not own NPCs. */
	TArray<TWeakObjectPtr<AActor>> TargetQueue;
	
	

};

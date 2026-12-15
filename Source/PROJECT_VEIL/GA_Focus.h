// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_Focus.generated.h"


class UTargetingComponent;


/**
 * 
 */
UCLASS()
class PROJECT_VEIL_API UGA_Focus : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	UGA_Focus();
	
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override ;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
private:
	UFUNCTION()
	void OnMarkEventReceived(FGameplayEventData Payload);
	
	TWeakObjectPtr<UTargetingComponent> TargetingComponent;


};

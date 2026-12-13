// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_Focus.h"
#include "VeilGameplayTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogFocus, Log , All);

UGA_Focus::UGA_Focus()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
	
	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(VeilTags::Ability_Focus);
	SetAssetTags(AssetTagContainer);
	
	ActivationOwnedTags.AddTag(VeilTags::State_Focus);
	ActivationBlockedTags.AddTag(VeilTags::State_Executing);
	
	
	
}

void UGA_Focus::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle,ActorInfo,ActivationInfo))
	{
		EndAbility(Handle,ActorInfo,ActivationInfo,true ,true );
		return;
	}
	UE_LOG(LogFocus, Display, TEXT("Focus activated"));
}

void UGA_Focus::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UE_LOG(LogFocus, Display, TEXT("Focus ended, Cancelled: %s"), bWasCancelled);
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

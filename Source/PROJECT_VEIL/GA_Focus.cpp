// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_Focus.h"
#include "VeilGameplayTags.h"

UGA_Focus::UGA_Focus()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
	
	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(VeilTags::Ability_Focus);
	SetAssetTags(AssetTagContainer);
	
	ActivationOwnedTags.AddTag(VeilTags::State_Focus);
	ActivationBlockedTags.AddTag(VeilTags::State_Executing);
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_Focus.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "TargetingComponent.h"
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
	AActor* Avatar = GetAvatarActorFromActorInfo();
	TargetingComponent = Avatar ? Avatar->FindComponentByClass<UTargetingComponent>() : nullptr;
	if (!TargetingComponent.IsValid())
	{
		UE_LOG(LogFocus, Warning, TEXT("No TargetingComponent on %s"), *GetNameSafe(Avatar));
		EndAbility(Handle,ActorInfo,ActivationInfo,true ,true );
		return;
	}
	TargetingComponent->ClearSelection();
	UAbilityTask_WaitGameplayEvent* MarkTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, VeilTags::Event_Focus_Mark, nullptr, false, true);
	MarkTask->EventReceived.AddDynamic(this, &UGA_Focus::OnMarkEventReceived);
	MarkTask->ReadyForActivation();
	UE_LOG(LogFocus, Display, TEXT("Focus activated"));
}

void UGA_Focus::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UE_LOG(LogFocus, Display, TEXT("Focus ended, Cancelled: %d"), bWasCancelled);
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGA_Focus::OnMarkEventReceived(FGameplayEventData Payload)
{
	UTargetingComponent* Targeting = TargetingComponent.Get();
	if (!Targeting)
	{
		return;
	}
	const bool bChanged = Targeting->ToggleSelection(Targeting->GetCurrentAimedTarget());
	UE_LOG(LogFocus, Display, TEXT("Mark: changed = %s"), bChanged ? TEXT("true") : TEXT("false"));
}

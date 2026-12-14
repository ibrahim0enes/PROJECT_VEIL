// Fill out your copyright notice in the Description page of Project Settings.

#include "TimeDilationComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "VeilGameplayTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogTimeDilation, Log , All);

UTimeDilationComponent::UTimeDilationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SlowingTags.AddTag(VeilTags::State_Focus);
	SlowingTags.AddTag(VeilTags::State_Executing);
}

void UTimeDilationComponent::BeginPlay()
{
	Super::BeginPlay();
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	
	if (!ASC)
	{
		UE_LOG(LogTimeDilation, Warning, TEXT("No ASC found on %s"), *GetNameSafe(GetOwner()));
		return;
	}
	CachedASC = ASC;
	for (const FGameplayTag& Tag : SlowingTags)
	{
		TagEventHandles.Add(Tag, ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UTimeDilationComponent::OnSlowingTagChanged));
	}
	UpdateTimeDilation();
}

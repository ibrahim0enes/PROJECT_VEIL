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

void UTimeDilationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = CachedASC.Get())
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : TagEventHandles)
		{
			ASC->UnregisterGameplayTagEvent(Pair.Value, Pair.Key, EGameplayTagEventType::NewOrRemoved);
		}
	}
	TagEventHandles.Empty();
	CachedASC.Reset();
	Super::EndPlay(EndPlayReason);
}

void UTimeDilationComponent::OnSlowingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UE_LOG(LogTimeDilation, Log, TEXT("Tag changed: %s, NewCount: %d"), *Tag.ToString(), NewCount);
	UpdateTimeDilation();
}

void UTimeDilationComponent::UpdateTimeDilation()
{
	UE_LOG(LogTimeDilation, Log, TEXT("UpdateTimeDilation called"));
}

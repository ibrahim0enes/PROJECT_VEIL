// Fill out your copyright notice in the Description page of Project Settings.

#include "TimeDilationComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Kismet/GameplayStatics.h"
#include "VeilGameplayTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogTimeDilation, Log , All);

UTimeDilationComponent::UTimeDilationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SlowingTags.AddTag(VeilTags::State_Focus);
	SlowingTags.AddTag(VeilTags::State_Executing);
	CompensateOwnerTags.AddTag(VeilTags::State_Executing);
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
	FGameplayTagContainer WatchedTags;
	WatchedTags.AppendTags(SlowingTags);
	WatchedTags.AppendTags(CompensateOwnerTags);
	for (const FGameplayTag& Tag : WatchedTags)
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
	
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	AActor* OwnerActor = GetOwner();
	if (OwnerActor)
	{
		OwnerActor->CustomTimeDilation = 1.0f;
	}
	
	Super::EndPlay(EndPlayReason);
}

void UTimeDilationComponent::OnSlowingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UE_LOG(LogTimeDilation, Log, TEXT("Tag changed: %s, NewCount: %d"), *Tag.ToString(), NewCount);
	UpdateTimeDilation();
}

// This component is the sole owner of global time dilation. Normal time is assumed to be 1.0.
void UTimeDilationComponent::UpdateTimeDilation()
{
	UAbilitySystemComponent* ASC = CachedASC.Get();
	if (!ASC)
	{
		return;
	}
	const bool bShouldSlow = ASC->HasAnyMatchingGameplayTags(SlowingTags);
	const bool bShouldCompensate = bShouldSlow && ASC->HasAnyMatchingGameplayTags(CompensateOwnerTags);
	const float TargetGlobal = bShouldSlow ? SlowTimeDilation : 1.0f;
	UGameplayStatics::SetGlobalTimeDilation(this, TargetGlobal);
	const float ActualGlobal = UGameplayStatics::GetGlobalTimeDilation(this);
	
	AActor* OwnerActor  = GetOwner();
	if (!OwnerActor )
	{
		return;
	}
	
	const float OwnerDilation = (bShouldCompensate) ? 1.0f / FMath::Max(ActualGlobal, KINDA_SMALL_NUMBER) : 1.0f;
	OwnerActor->CustomTimeDilation = OwnerDilation;

	UE_LOG(LogTimeDilation, Log, TEXT("Slowed: %s, Compensate: %s, Global: %.2f, Owner: %.2f"),
		bShouldSlow ? TEXT("true") : TEXT("false"),
		bShouldCompensate ? TEXT("true") : TEXT("false"),
		ActualGlobal,
		OwnerDilation);
	
}

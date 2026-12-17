// Fill out your copyright notice in the Description page of Project Settings.


#include "ExecutionCameraComponent.h"
#include "VeilGameplayTags.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogExecutionCamera, Log, All);

UExecutionCameraComponent::UExecutionCameraComponent()
{
	// Inactive by default: FollowCamera drives the view in normal play
	bAutoActivate = false;
	
	// Free in the world: attached, but does not follow the character
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	
	// Tick only while traveling (enabled in 9.7b)
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	
	ControlTags.AddTag(VeilTags::State_Executing);
}



void UExecutionCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!ASC)
	{
		UE_LOG(LogExecutionCamera, Warning, TEXT("%s: owner has no ASC"), *GetNameSafe(GetOwner()));
		return;
	}
	CachedASC = ASC;
	for (const FGameplayTag& Tag : ControlTags)
	{
		const FDelegateHandle Handle = ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UExecutionCameraComponent::OnControlTagChanged);
		ControlTagHandles.Add(Tag, Handle);
	}
	
	// Initial sync
	if (ASC->HasAnyMatchingGameplayTags(ControlTags))
	{
		TakeControl();
	}
	
}

void UExecutionCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = CachedASC.Get())
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : ControlTagHandles)
		{
			ASC->UnregisterGameplayTagEvent(Pair.Value, Pair.Key, EGameplayTagEventType::NewOrRemoved);
		}
	}
	ControlTagHandles.Reset();
	CachedASC.Reset();
	
	if (IsControllingView())
	{
		ReleaseControl();
	}
	Super::EndPlay(EndPlayReason);
}

void UExecutionCameraComponent::SetGameplayCamera(UCameraComponent* InCamera)
{
	GameplayCamera = InCamera;
}

bool UExecutionCameraComponent::IsControllingView() const
{
	return IsActive();
}

void UExecutionCameraComponent::OnControlTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UAbilitySystemComponent* ASC = CachedASC.Get();
	if (!ASC)
	{
		return;
	}
	
	const bool bShouldControl = ASC->HasAnyMatchingGameplayTags(ControlTags);
	if (bShouldControl && !IsControllingView())
	{
		TakeControl();
	}
	else if (!bShouldControl && IsControllingView())
	{
		ReleaseControl();
	}
}

void UExecutionCameraComponent::TakeControl()
{
	UCameraComponent* Camera = GameplayCamera.Get();
	if (!Camera)
	{
		UE_LOG(LogExecutionCamera, Warning, TEXT("No GameplayCamera set, call SetGameplayCamera"));
		return;
	}
	
	// Invisible handover: same place, same lens
	SetWorldLocationAndRotation(Camera->GetComponentLocation(), Camera->GetComponentRotation());
	SetFieldOfView(Camera->FieldOfView);
	
	// Activate self first, then deactivate the other: never zero active cameras
	Activate();
	Camera->Deactivate();
	
	UE_LOG(LogExecutionCamera, Log, TEXT("Execution camera took control"));
}

void UExecutionCameraComponent::ReleaseControl()
{
	if (UCameraComponent* Camera = GameplayCamera.Get())
	{
		Camera->Activate();	
	}
	Deactivate();

	// Stop any travel in progress (travel arrives in 10.3)
	SetComponentTickEnabled(false);
	UE_LOG(LogExecutionCamera, Log, TEXT("Execution camera released control"));
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "ExecutionCameraComponent.h"
#include "VeilGameplayTags.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/InputSettings.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogExecutionCamera, Log, All);

UExecutionCameraComponent::UExecutionCameraComponent()
{
	// Inactive by default: FollowCamera drives the view in normal play
	bAutoActivate = false;
	
	// Free in the world: attached, but does not follow the character
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	
	// Tick only while traveling (enabled in 10.3)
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

void UExecutionCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TravelElapsed += FApp::GetDeltaTime();
	
	// Progress of the travel, 0 = start, 1 = arrived
	const float Alpha = FMath::Clamp(TravelElapsed / ActiveTravelDuration, 0.f, 1.f);
	
	// Slow start, slow stop
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, EaseExponent);
	
	const FVector NewLocation = FMath::Lerp(TravelStartLocation, TravelEndLocation, Eased);
	const FQuat NewRotation = FQuat::Slerp(TravelStartRotation, TravelEndRotation, Eased);
	SetWorldLocationAndRotation(NewLocation, NewRotation);
	
	// Arrived and held still for ArrivalHold: the shot is ready
	if (TravelElapsed >= ActiveTravelDuration + ArrivalHold)
	{
		// First stop ticking, then announce: the listener may start a new travel in the same call
		SetComponentTickEnabled(false);
		
		if (UAbilitySystemComponent* ASC = CachedASC.Get())
		{
			FGameplayEventData Payload;
			Payload.EventTag = VeilTags::Event_Camera_Arrived;
			Payload.Instigator = GetOwner();
			ASC->HandleGameplayEvent(Payload.EventTag, &Payload);
		}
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

bool UExecutionCameraComponent::FrameShot(const AActor* Subject, const AActor* Target)
{
	if (!Subject || !Target)
	{
		UE_LOG(LogExecutionCamera, Warning, TEXT("FrameShot: Subject or Target is null"));
		return false;
	}

	const FVector SubjectLocation = Subject->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();

	const float FacingYaw = (TargetLocation - SubjectLocation).Rotation().Yaw;

	const FVector FocusPoint = (SubjectLocation + TargetLocation) * 0.5f + FVector(0.f, 0.f, FocusHeight);

	const FVector ShotDir = FRotator(ShotPitch, FacingYaw + ShotYawOffset, 0.f).Vector();

	const FVector ShotLocation = FocusPoint - ShotDir * ShotDistance;

	return StartTravel(ShotLocation, ShotDir.Rotation(), TravelDuration);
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
	ImpactStart = -1.0;
	if (UCameraComponent* Camera = GameplayCamera.Get())
	{
		Camera->Activate();	
	}
	Deactivate();

	// Stop any travel in progress (travel arrives in 10.3)
	SetComponentTickEnabled(false);
	UE_LOG(LogExecutionCamera, Log, TEXT("Execution camera released control"));
}

void UExecutionCameraComponent::PlayImpact(bool bFinalTarget)
{
	if (IsControllingView() && ImpactStrength > 0.f)
	{
		ImpactStart = FApp::GetCurrentTime();
		bFinalImpact = bFinalTarget;
	}
}

void UExecutionCameraComponent::GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView)
{
	Super::GetCameraView(DeltaTime, DesiredView);
	if (ImpactStart < 0.0)
	{
		return;
	}

	// Only touch the rendered view. The next travel still starts at the exact shot.
	const float Age = FMath::Max(0.f, static_cast<float>(FApp::GetCurrentTime() - ImpactStart));
	const float Duration = bFinalImpact ? 0.78f : 0.24f;
	if (Age >= Duration)
	{
		ImpactStart = -1.0;
		return;
	}

	const float Strength = ImpactStrength * (bFinalImpact ? 1.3f : 1.f);
	const float Kick = Strength * FMath::Square(FMath::Max(0.f, 1.f - Age / 0.12f));
	DesiredView.Rotation.Pitch += 0.62f * Kick * FMath::Cos(75.f * Age);
	DesiredView.Rotation.Roll += 0.35f * Kick * FMath::Sin(64.f * Age);
	DesiredView.FOV -= Strength * (bFinalImpact ? 1.6f : 0.85f) * FMath::Sin(PI * Age / Duration);

	if (Age < 0.065f)
	{
		const float Pulse = Strength * FMath::Square(1.f - Age / 0.065f);
		DesiredView.PostProcessBlendWeight = 1.f;
		DesiredView.PostProcessSettings.bOverride_SceneColorTint = true;
		DesiredView.PostProcessSettings.SceneColorTint = FLinearColor(1.f + 0.23f * Pulse, 1.f + 0.17f * Pulse, 1.f + 0.08f * Pulse);
	}
}

bool UExecutionCameraComponent::StartTravel(const FVector& Location, const FRotator& Rotation, float Duration)
{
	ImpactStart = -1.0;
	TravelStartLocation = GetComponentLocation();
	TravelStartRotation = GetComponentQuat();
	TravelEndLocation = Location;
	TravelEndRotation = Rotation.Quaternion();
	
	if (Duration > 0.0f)
	{
		ActiveTravelDuration = Duration;
		TravelElapsed = 0.f;
		SetComponentTickEnabled(true);
		return true;
	}
	else
	{
		SetWorldLocationAndRotation(Location, Rotation);
		SetComponentTickEnabled(false);
		return false;
	}
}

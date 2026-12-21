// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "GameplayTagContainer.h"
#include "ExecutionCameraComponent.generated.h"

class UAbilitySystemComponent;

/**
 * 
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT_VEIL_API UExecutionCameraComponent : public UCameraComponent
{
	GENERATED_BODY()
	
	
public:
	UExecutionCameraComponent();
	
	/** The spring arm camera we take over from and return to. Set by the owning character. */
	void SetGameplayCamera(UCameraComponent* InCamera);

	void PlayImpact(bool bFinalTarget);
	virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;
	
	/** True while this camera is the active view. */
	bool IsControllingView() const;
	
	bool FrameShot(const AActor* Subject, const AActor* Target);
	
protected:
	virtual void BeginPlay() override;
	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	/** While the owner's ASC has any of these tags, this camera controls the view. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera")
	FGameplayTagContainer ControlTags;
	
	/** Camera yaw offset from the attacker's facing direction. Positive = camera to the right. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Shot", meta = (ClampMin = "-180.0", ClampMax = "180.0", Units = "Degrees"))
	float ShotYawOffset = 72.0f;
	
	/** Camera pitch. Negative = looking down. Kept off +-90 to avoid gimbal lock. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Shot", meta = (ClampMin = "-89.0", ClampMax = "89.0", Units = "Degrees"))
	float ShotPitch = -10.0f;

	/** Distance from the focus point to the camera. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Shot", meta = (ClampMin = "0.0", Units = "cm"))
	float ShotDistance = 300.0f;
	
	/** Focus point height above the midpoint of attacker and target. Negative = lower. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Shot", meta = (Units = "cm"))
	float FocusHeight = 12.0f;
	
	/** Travel time in real seconds (ignores time dilation). 0 = hard cut. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Travel", meta = (ClampMin = "0.0", Units = "s"))
	float TravelDuration = 0.35f;
	
	/** Ease in/out strength. 1 = linear, higher = softer start and stop. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Travel", meta = (ClampMin = "1.0"))
	float EaseExponent = 2.0f;
	
	/** Real seconds the camera holds still after arriving, before it announces arrival. Gives the viewer time to read the shot. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Travel", meta = (ClampMin = "0.0", Units = "s"))
	float ArrivalHold = 0.15f;
	
private:
	/** Zero disables shake, lens push and the light pulse together. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera|Impact", meta = (ClampMin = "0", ClampMax = "2"))
	float ImpactStrength = 1.f;

	double ImpactStart = -1.0;
	bool bFinalImpact = false;

	TWeakObjectPtr<UCameraComponent> GameplayCamera;
	
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;
	
	/** One subscription per control tag, removed in EndPlay. */
	TMap<FGameplayTag, FDelegateHandle> ControlTagHandles;
	
	/** Travel state: runtime only, not saved or shown in the editor. */
	FVector TravelStartLocation = FVector::ZeroVector;
	FVector TravelEndLocation = FVector::ZeroVector;
	
	/** Quaternions so Slerp takes the shortest path (no 179 to -179 spin). */
	FQuat TravelStartRotation = FQuat::Identity;
	FQuat TravelEndRotation = FQuat::Identity;
	
	/** Duration of the travel in progress. Separate from TravelDuration so a call can pass its own. */
	float ActiveTravelDuration = 0.f;
	
	/** Real seconds elapsed since the travel started. */
	float TravelElapsed = 0.f;
	
	void OnControlTagChanged(const FGameplayTag Tag, int32 NewCount);
	
	void TakeControl();
	
	void ReleaseControl();
	
	bool StartTravel(const FVector& Location, const FRotator& Rotation, float Duration);
};

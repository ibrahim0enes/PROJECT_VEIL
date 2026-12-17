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
	
	/** True while this camera is the active view. */
	bool IsControllingView() const;
	
protected:
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	/** While the owner's ASC has any of these tags, this camera controls the view. */
	UPROPERTY(EditDefaultsOnly, Category = "Execution Camera")
	FGameplayTagContainer ControlTags;
	
private:
	TWeakObjectPtr<UCameraComponent> GameplayCamera;
	
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;
	
	/** One subscription per control tag, removed in EndPlay. */
	TMap<FGameplayTag, FDelegateHandle> ControlTagHandles;
	
	void OnControlTagChanged(const FGameplayTag Tag, int32 NewCount);
	
	void TakeControl();
	
	void ReleaseControl();
};

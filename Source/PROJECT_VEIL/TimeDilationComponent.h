// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TimeDilationComponent.generated.h"

class UAbilitySystemComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECT_VEIL_API UTimeDilationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UTimeDilationComponent();

	
protected:

	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(EditDefaultsOnly, Category="Time Dilation")
	FGameplayTagContainer SlowingTags;
	
	UPROPERTY(EditDefaultsOnly, Category="Time Dilation", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float SlowTimeDilation = 0.1f;
	
	UPROPERTY(EditDefaultsOnly, Category="Time Dilation")
	FGameplayTagContainer CompensateOwnerTags;
	
private:
	void OnSlowingTagChanged(const FGameplayTag Tag, int32 NewCount);
	
	void UpdateTimeDilation();
	
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;
	
	TMap<FGameplayTag, FDelegateHandle> TagEventHandles;
};

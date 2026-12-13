// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TimeDilationComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECT_VEIL_API UTimeDilationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UTimeDilationComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category="Time Dilation")
	FGameplayTagContainer SlowingTags;
	
	UPROPERTY(EditDefaultsOnly, Category="Time Dilation", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float SlowTimeDilation = 0.1f;
	
	UPROPERTY(EditDefaultsOnly, Category="Time Dilation")
	bool bCompensateOwner = true;
	
private:
};

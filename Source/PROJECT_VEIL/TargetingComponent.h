// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TargetingComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECT_VEIL_API UTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UTargetingComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TargetingComponent", 
		meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "5000.0", Units = "cm"))
	float Radius = 1000.0f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TargetingComponent")
	TObjectPtr<AActor> TargetActors;
		
	UFUNCTION(BlueprintCallable, Category = "TargetingComponent")
	void AddTarget(AActor* NewTarget);
	
	UFUNCTION(BlueprintCallable, Category = "TargetingComponent")
	void RemoveTarget(AActor* Target);
	
	UFUNCTION(Blueprintable, Category = "TargetingComponent")
	void FindTargets();
	
	
};

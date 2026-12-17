// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameFramework/Actor.h"
#include "Targetable.generated.h"


class AActor;


// This class does not need to be modified.
UINTERFACE(MinimalAPI, Blueprintable)
class UTargetable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PROJECT_VEIL_API ITargetable
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = Targetable)
	bool IsTargetable();
	
	/** Single source of truth for targetability checks: valid, implements ITargetable, and IsTargetable() returns true. */
	static bool IsActorTargetable(AActor* Actor);
	
	virtual bool IsTargetable_Implementation();
};

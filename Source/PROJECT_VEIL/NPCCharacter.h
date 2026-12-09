// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Targetable.h"
#include "NPCCharacter.generated.h"

UCLASS()
class PROJECT_VEIL_API ANPCCharacter : public ACharacter , public ITargetable
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ANPCCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	virtual bool IsTargetable_Implementation() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsNeutralized = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsTargetingDisabled = false;
};

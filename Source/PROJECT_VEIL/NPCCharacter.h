// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Targetable.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "NPCCharacter.generated.h"

class UAbilitySystemComponent;


UCLASS()
class PROJECT_VEIL_API ANPCCharacter : public ACharacter , public ITargetable , public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ANPCCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

public:
	virtual bool IsTargetable_Implementation() override;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsNeutralized = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsTargetingDisabled = false;
};

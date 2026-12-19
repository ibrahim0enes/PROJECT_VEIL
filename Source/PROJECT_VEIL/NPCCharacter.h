// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Targetable.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "NPCCharacter.generated.h"

class UAbilitySystemComponent;
class UAnimMontage;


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
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	
	/** Designer switch: exclude this NPC from targeting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting")
	bool bIsTargetingDisabled = false;

	/** One-shot reaction. Leave empty to go straight to ragdoll. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neutralization")
	TObjectPtr<UAnimMontage> HitReactionMontage;

public:
	virtual bool IsTargetable_Implementation() override;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	/** True while State.Neutralized is on our ASC. Single source of truth. */
	UFUNCTION(BlueprintPure, Category = "State")
	bool IsNeutralized() const;

private:
	/** Subscription to State.Neutralized, removed in EndPlay. */
	FDelegateHandle NeutralizedTagHandle;
	
	void OnNeutralizedTagChanged(const FGameplayTag Tag, int32 NewCount);
	
	/** Disable gameplay immediately, then hand the final reaction pose to physics. */
	void HandleNeutralized();
	void OnHitReactionBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	void StartRagdoll();
	
};

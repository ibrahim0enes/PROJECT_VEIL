// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "AnimNotify_SendGameplayEvent.generated.h"

/** Sends a gameplay event with EventTag to the mesh owner's ASC. Reusable for any animation-timed event. */

UCLASS(meta = (DisplayName = "Send Gameplay Event"))
class PROJECT_VEIL_API UAnimNotify_SendGameplayEvent : public UAnimNotify
{
	GENERATED_BODY()
	
public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	
	virtual FString GetNotifyName_Implementation() const override;
	
protected:
	/** Gameplay event sent to the mesh owner's ASC when this notify fires. */
	UPROPERTY(EditAnywhere, Category = "GAS", meta = (Categories = "Event"))
	FGameplayTag EventTag;
};

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TargetingComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSelectionChanged);


/**
 * Scans the owner's surroundings and collects candidate actors.
 * The Focus system reads candidates from this component.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT_VEIL_API UTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTargetingComponent();

	/** Scans around the owner and refreshes CandidateActors. */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void FindTargets();
	
	/** Traces from the player's view point and returns the valid target under the crosshair, or nullptr. */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	AActor* FindAimedTarget();
	
	/** Adds or removes a target. Returns true if the selection changed */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool ToggleSelection(AActor* Target);
	
	/** Clears all selected targets */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void ClearSelection();
	
	/** Broadcast when SelectedTargets changes */
	UPROPERTY(BlueprintAssignable, Category = "Targeting")
	FOnSelectionChanged OnSelectionChanged;
	
	/** Scan radius around the owner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting",
		meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "5000.0", Units = "cm"))
	float Radius = 1500.0f;
	
	/** Valid targets found by the last FindTargets() scan. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	TArray<TObjectPtr<AActor>> CandidateActors;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting|Debug")
	bool bDrawDebug = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting|Debug",
		meta = (EditCondition = "bDrawDebug", ClampMin = "0.0", Units = "s"))
	float DebugDuration = 5.0f;
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Targeting", meta = (ClampMin = "1"))
	int32 MaxSelectedTargets = 5;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Targeting")
	TArray<TObjectPtr<AActor>> SelectedTargets;
private:
	bool IsValidTarget(AActor *Actor) const;
	
	bool IsWithinRange(const AActor* Target) const; 

};

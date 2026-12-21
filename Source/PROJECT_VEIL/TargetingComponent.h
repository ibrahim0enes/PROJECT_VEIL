#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TargetingComponent.generated.h"

class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSelectionChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTargetingActiveChanged, bool, bIsActive);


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
	/** Target currently under the crosshair while in Focus, or nullptr. */
	FORCEINLINE AActor* GetCurrentAimedTarget() const {return CurrentAimedTarget;}
	
	/** True while Focus targeting is running. Lets late subscribers sync. */
	FORCEINLINE bool IsTargetingActive() const {return IsComponentTickEnabled();}
	
	/** Maximum number of targets that can be selected. */
	FORCEINLINE int32 GetMaxSelectedTargets() const {return MaxSelectedTargets;}
	
	/** Currently selected targets (read-only). */
	FORCEINLINE const TArray<TObjectPtr<AActor>>& GetSelectedTargets() const { return SelectedTargets; }
	
	/** Broadcast when SelectedTargets changes */
	UPROPERTY(BlueprintAssignable, Category = "Targeting")
	FOnSelectionChanged OnSelectionChanged;
	
	/** Broadcast when Focus targeting turns on or off. */
	UPROPERTY(BlueprintAssignable, Category = "Targeting")
	FOnTargetingActiveChanged OnTargetingActiveChanged;
	
	/** Scan radius around the owner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting",
		meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "5000.0", Units = "cm"))
	float Radius = 1500.0f;
	
	/** Valid targets found by the last FindTargets() scan. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	TArray<TObjectPtr<AActor>> CandidateActors;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting|Debug")
	bool bDrawDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting|Debug",
		meta = (EditCondition = "bDrawDebug", ClampMin = "0.0", Units = "s"))
	float DebugDuration = 5.0f;
protected:
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;
	
	UPROPERTY(EditDefaultsOnly, Category = "Targeting", meta = (ClampMin = "1"))
	int32 MaxSelectedTargets = 5;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Targeting")
	TArray<TObjectPtr<AActor>> SelectedTargets;
	
	/** Valid target under the crosshair, updated every tick while in Focus. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Targeting")
	TObjectPtr<AActor> CurrentAimedTarget;
	
private:
	void OnFocusTagChanged(const FGameplayTag Tag, int32 NewCount);
	
	float GetDebugLifetime() const;
	
	void DrawSelectionDebug() const;
	
	bool IsValidTarget(AActor *Actor) const;
	
	bool IsWithinRange(const AActor* Target) const;
	
	void PruneSelection();
	
	TWeakObjectPtr<UAbilitySystemComponent>  CachedASC;
	
	FDelegateHandle FocusTagHandle;
	
	
};

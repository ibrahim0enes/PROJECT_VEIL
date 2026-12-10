#include "TargetingComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "DrawDebugHelpers.h"
#include "Targetable.h"

DEFINE_LOG_CATEGORY_STATIC(LogTargeting, Log, All);

UTargetingComponent::UTargetingComponent()
{
	// Scans run on demand, no tick needed.
	PrimaryComponentTick.bCanEverTick = false;
}

void UTargetingComponent::FindTargets()
{
	CandidateActors.Reset();

	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!OwnerActor || !World)
	{
		return;
	}

	const FVector Center = OwnerActor->GetActorLocation();

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	// Named stat tag + ignore the owner.
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TargetingFindTargets), false, OwnerActor);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(
		Overlaps,
		Center,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(Radius),
		QueryParams);

	for (const FOverlapResult& Result : Overlaps)
	{
		AActor* Actor = Result.GetActor();
		if (!IsValidTarget(Actor))
		{
			continue;
		}

		CandidateActors.AddUnique(Actor);
	}

	// Raw overlap count vs unique actors (Step 3 Targetable Actors).
	UE_LOG(LogTargeting, Log, TEXT("FindTargets: %d overlaps, %d unique candidates"),
		Overlaps.Num(), CandidateActors.Num());

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		for (const AActor* Actor : CandidateActors)
		{
			DrawDebugLine(World, Center, Actor->GetActorLocation(), FColor::Yellow, false, DebugDuration, 0, 2.0f);
		}

		const FColor SphereColor = CandidateActors.IsEmpty() ? FColor::Red : FColor::Green;
		DrawDebugSphere(World, Center, Radius, 16, SphereColor, false, DebugDuration, 0, 2.0f);
	}
#endif
}

bool UTargetingComponent::IsValidTarget(AActor* Actor) const
{
	if (IsValid(Actor) && Actor->Implements<UTargetable>() && ITargetable::Execute_IsTargetable(Actor))
	{
		return true;
	}
	return false;
}

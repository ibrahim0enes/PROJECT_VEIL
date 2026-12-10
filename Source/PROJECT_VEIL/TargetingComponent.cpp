#include "TargetingComponent.h"

#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "PROJECT_VEIL.h"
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
	ObjectParams.AddObjectTypesToQuery(ECC_Targetable);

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

// Total overlap results vs unique actors that passed IsValidTarget().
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

AActor* UTargetingComponent::FindAimedTarget()
{
	AActor* AimedTarget = nullptr;
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return nullptr;
	}
	
	AController* ActorController = OwnerPawn->GetController();
	if (!ActorController)
	{
		return nullptr;
	}
	UWorld* ActorWorld = GetWorld();
	if (!ActorWorld)
	{
		return nullptr;
	}
	
	FVector Start;
	FRotator Rotation;
	ActorController->GetPlayerViewPoint(Start, Rotation);
	const FVector End = Start + Rotation.Vector() * TraceDistance;
	
	FHitResult Hit;
	FCollisionQueryParams  Params (SCENE_QUERY_STAT(TargetingFindAimedTarget), false, OwnerPawn);
	
	const bool bHit = ActorWorld->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	if (bHit)
	{
		AActor* HitActor = Hit.GetActor();
		if (IsValid(HitActor) && FVector::DistSquared(OwnerPawn->GetActorLocation(), HitActor->GetActorLocation()) <= Radius * Radius && IsValidTarget(HitActor))
		{
			AimedTarget = HitActor;
		}
	}
	
#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		const FVector LineEnd = bHit ? Hit.ImpactPoint : End;
		const FColor Color = AimedTarget ? FColor::Green : FColor::Red;

		DrawDebugLine(ActorWorld, Start, LineEnd, Color, false, DebugDuration, 0, 2.0f);

		if (bHit)
		{
			DrawDebugPoint(ActorWorld, Hit.ImpactPoint, 12.0f, Color, false, DebugDuration);
		}
	}
#endif

	return AimedTarget;
}

bool UTargetingComponent::IsValidTarget(AActor* Actor) const
{
	return (IsValid(Actor) && Actor->Implements<UTargetable>() && ITargetable::Execute_IsTargetable(Actor)) ;
}

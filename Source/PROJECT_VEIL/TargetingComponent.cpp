#include "TargetingComponent.h"

#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "DrawDebugHelpers.h"
#include "PROJECT_VEIL.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "VeilGameplayTags.h"
#include "Targetable.h"

DEFINE_LOG_CATEGORY_STATIC(LogTargeting, Log, All);



#if ENABLE_DRAW_DEBUG
namespace TargetingDebug
{
	// Height above the actor origin where debug names are drawn.
	constexpr float NameZOffset = 120.0f;

	// Radius of the highlight sphere around the aimed target.
	constexpr float AimedHighlightRadius = 60.0f;

	// Readable name for debug drawing. Uses the Outliner label in editor builds.
	FString GetDebugName(const AActor* Actor)
	{
#if WITH_EDITOR
		return Actor->GetActorLabel();
#else
		return Actor->GetName();
#endif
	}
}
#endif

UTargetingComponent::UTargetingComponent()
{
	// Ticks only while the owner is in Focus
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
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
		
		if (!IsWithinRange (Actor))
		{
			continue;
		}
		CandidateActors.AddUnique(Actor);
	}

	// Total overlap results vs unique actors that passed IsValidTarget() and IsWithinRange().
	UE_LOG(LogTargeting, Log, TEXT("FindTargets: %d overlaps, %d unique candidates"),
		Overlaps.Num(), CandidateActors.Num());

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		for (const AActor* Actor : CandidateActors)
		{
			const FVector ActorLocation = Actor->GetActorLocation();

			DrawDebugLine(World, Center, ActorLocation, FColor::Yellow, false, GetDebugLifetime(), 0, 2.0f);
			DrawDebugString(World, ActorLocation + FVector(0.0f, 0.0f, TargetingDebug::NameZOffset),
				TargetingDebug::GetDebugName(Actor), nullptr, FColor::Yellow, GetDebugLifetime(), true);
		}

		const FColor SphereColor = CandidateActors.IsEmpty() ? FColor::Red : FColor::Green;
		DrawDebugSphere(World, Center, Radius, 16, SphereColor, false, GetDebugLifetime(), 0, 2.0f);
	}
#endif
}

AActor* UTargetingComponent::FindAimedTarget()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerPawn || !World)
	{
		return nullptr;
	}

	AController* OwnerController = OwnerPawn->GetController();
	if (!OwnerController)
	{
		return nullptr;
	}

	FVector Start;
	FRotator Rotation;
	OwnerController->GetPlayerViewPoint(Start, Rotation);
	const float TraceLength = FVector::Dist(Start , OwnerPawn->GetActorLocation())+ Radius;
	const FVector End = Start + Rotation.Vector() * TraceLength;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(TargetingFindAimedTarget), false, OwnerPawn);

	TArray<AActor*> AttachedActors;
	OwnerPawn->GetAttachedActors(AttachedActors, true, true);
	Params.AddIgnoredActors(AttachedActors);
	
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	AActor* AimedTarget = nullptr;
	if (bHit)
	{
		AActor* HitActor = Hit.GetActor();

		if (IsValidTarget(HitActor) && IsWithinRange(HitActor))
		{
			AimedTarget = HitActor;
		}
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		const FColor LineColor = AimedTarget ? FColor::Green : FColor::Red;
		const FVector LineEnd = bHit ? Hit.ImpactPoint : End;

		DrawDebugLine(World, Start, LineEnd, LineColor, false, GetDebugLifetime(), 0, 2.0f);

		if (bHit)
		{
			DrawDebugPoint(World, Hit.ImpactPoint, 12.0f, LineColor, false, GetDebugLifetime());
		}

		if (AimedTarget)
		{
			const FVector TargetLocation = AimedTarget->GetActorLocation();

			DrawDebugSphere(World, TargetLocation, TargetingDebug::AimedHighlightRadius, 12, FColor::Green, false, GetDebugLifetime(), 0, 2.0f);
			DrawDebugString(World, TargetLocation + FVector(0.0f, 0.0f, TargetingDebug::NameZOffset),
				TargetingDebug::GetDebugName(AimedTarget), nullptr, FColor::Green, GetDebugLifetime(), true);
		}
	}
#endif

	return AimedTarget;
}

bool UTargetingComponent::ToggleSelection(AActor* Target)
{
	if (!IsValidTarget(Target) || !IsWithinRange(Target))
	{
		return false;
	}
	
	if (SelectedTargets.Remove(Target) > 0)
	{
		OnSelectionChanged.Broadcast();
		return true;
	}
	
	if (SelectedTargets.Num() >= MaxSelectedTargets)
	{
		UE_LOG(LogTargeting, Log, TEXT("Selection full"));
		return false;
	}
	
	SelectedTargets.Add(Target);
	OnSelectionChanged.Broadcast();
	return true;
}

void UTargetingComponent::ClearSelection()
{
	if (SelectedTargets.IsEmpty())
	{
		return;
	}
	SelectedTargets.Reset();
	OnSelectionChanged.Broadcast();
}

void UTargetingComponent::BeginPlay()
{
	Super::BeginPlay();

	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!ASC)
	{
		UE_LOG(LogTargeting, Warning, TEXT("No ASC found on %s"), *GetNameSafe(GetOwner()));
		return;
	}

	CachedASC = ASC;

	FocusTagHandle = ASC->RegisterGameplayTagEvent(VeilTags::State_Focus, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &UTargetingComponent::OnFocusTagChanged);

	// Sync with the current state in case the owner is already in Focus.
	OnFocusTagChanged(VeilTags::State_Focus, ASC->GetTagCount(VeilTags::State_Focus));
}


void UTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = CachedASC.Get())
	{
		ASC->UnregisterGameplayTagEvent(FocusTagHandle, VeilTags::State_Focus, EGameplayTagEventType::NewOrRemoved);
	}

	FocusTagHandle.Reset();
	CachedASC.Reset();

	Super::EndPlay(EndPlayReason);
}


void UTargetingComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	CurrentAimedTarget = FindAimedTarget();
	PruneSelection();
	DrawSelectionDebug();
}

void UTargetingComponent::OnFocusTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	const bool bActive = NewCount > 0;
	SetComponentTickEnabled(bActive);
	if (!bActive)
	{
		CurrentAimedTarget = nullptr;
	}
	OnTargetingActiveChanged.Broadcast(bActive);
}

float UTargetingComponent::GetDebugLifetime() const
{
	return IsComponentTickEnabled() ? -1.f : DebugDuration;
}

void UTargetingComponent::DrawSelectionDebug() const
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GetWorld();
	if (!bDrawDebug || !World)
	{
		return;
	}

	for (const AActor* Actor : SelectedTargets)
	{
		if (!IsValid(Actor))
		{
			continue;
		}

		// Above the green name label so the two don't overlap.
		const FVector MarkerLocation = Actor->GetActorLocation() + FVector(0.0f, 0.0f, 170.0f);

		DrawDebugSphere(World, MarkerLocation, 25.0f, 12, FColor::Orange, false, GetDebugLifetime(), 0, 2.0f);
		DrawDebugString(World, MarkerLocation, TEXT("SELECTED"), nullptr, FColor::Orange, GetDebugLifetime(), true);
	}
#endif
}


bool UTargetingComponent::IsValidTarget(AActor* Actor) const
{
	return IsValid(Actor) && Actor->Implements<UTargetable>() && ITargetable::Execute_IsTargetable(Actor);
}

bool UTargetingComponent::IsWithinRange(const AActor* Target) const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !Target)
	{
		return false;
	}
	return  FVector::DistSquared(OwnerActor->GetActorLocation(), Target ->GetActorLocation()) <= FMath::Square(Radius);
}

void UTargetingComponent::PruneSelection()
{
	// Same rule as ToggleSelection: selected means currently selectable.
	const int32 RemovedCount = SelectedTargets.RemoveAll([this](const TObjectPtr<AActor>& Actor)
	{
		return !IsValidTarget(Actor) || !IsWithinRange(Actor);
	});

	if (RemovedCount > 0)
	{
		UE_LOG(LogTargeting, Log, TEXT("Pruned %d targets"), RemovedCount);
		OnSelectionChanged.Broadcast();
	}
}

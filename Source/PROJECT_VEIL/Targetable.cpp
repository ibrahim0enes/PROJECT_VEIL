// Fill out your copyright notice in the Description page of Project Settings.


#include "Targetable.h"
#include "GameFramework/Actor.h"


// Add default functionality here for any ITargetable functions that are not pure virtual.



bool ITargetable::IsTargetable_Implementation()
{
	return false;
}

bool ITargetable::IsActorTargetable(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}
	
	if (!Actor->Implements<UTargetable>())
	{
		return false;
	}
	return Execute_IsTargetable(Actor);
}
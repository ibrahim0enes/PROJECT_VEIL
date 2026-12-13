// Fill out your copyright notice in the Description page of Project Settings.

#include "TimeDilationComponent.h"

#include "VeilGameplayTags.h"

UTimeDilationComponent::UTimeDilationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SlowingTags.AddTag(VeilTags::State_Focus);
	SlowingTags.AddTag(VeilTags::State_Executing);
}

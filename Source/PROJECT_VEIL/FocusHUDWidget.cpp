// Fill out your copyright notice in the Description page of Project Settings.


#include "FocusHUDWidget.h"
#include "GameFramework/Pawn.h"
#include "TargetingComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogFocusHUD, Log, All);


void UFocusHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	APawn* OwningPawn = GetOwningPlayerPawn();
	UTargetingComponent* Targeting = OwningPawn ? OwningPawn->FindComponentByClass<UTargetingComponent>() : nullptr;
	TargetingComponent = Targeting;
	
	if (!Targeting)
	{
		UE_LOG(LogFocusHUD, Warning, TEXT("No TargetingComponent found"));
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	
	Targeting->OnTargetingActiveChanged.AddDynamic(this, &UFocusHUDWidget::HandleTargetingActiveChanged);
	Targeting->OnSelectionChanged.AddDynamic(this, &UFocusHUDWidget::HandleSelectionChanged);
	HandleTargetingActiveChanged(Targeting->IsTargetingActive());
	HandleSelectionChanged();
}

void UFocusHUDWidget::HandleTargetingActiveChanged(bool bIsActive)
{
	SetVisibility(bIsActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UFocusHUDWidget::HandleSelectionChanged()
{
	UE_LOG(LogFocusHUD, Log, TEXT("Selection changed"));
}

void UFocusHUDWidget::NativeDestruct()
{
	if (UTargetingComponent* Targeting = TargetingComponent.Get())
	{
		Targeting->OnTargetingActiveChanged.RemoveDynamic(this, &UFocusHUDWidget::HandleTargetingActiveChanged);
		Targeting->OnSelectionChanged.RemoveDynamic(this, &UFocusHUDWidget::HandleSelectionChanged);
	}
	TargetingComponent.Reset();
	Super::NativeDestruct();
	
}



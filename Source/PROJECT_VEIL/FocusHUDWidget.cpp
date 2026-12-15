// Fill out your copyright notice in the Description page of Project Settings.


#include "FocusHUDWidget.h"
#include "GameFramework/Pawn.h"
#include "TargetingComponent.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"

#define LOCTEXT_NAMESPACE "FocusHUD"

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
	BuildMarkerPool(Targeting->GetMaxSelectedTargets());
	HandleTargetingActiveChanged(Targeting->IsTargetingActive());
	HandleSelectionChanged();
}

void UFocusHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const UTargetingComponent* Targeting = TargetingComponent.Get();
	if (!Targeting)
	{
		return;
	}
 
	UpdateMarker(AimMarker, Targeting->GetCurrentAimedTarget());
	const TArray<TObjectPtr<AActor>>& Selected = Targeting->GetSelectedTargets();
	for (int32 i = 0; i < SelectedMarkers.Num(); ++i)
	{
		const AActor* Target = i < Selected.Num() ? Selected[i].Get() : nullptr;
		UpdateMarker(SelectedMarkers[i].Get(), Target);
	}

	
}

void UFocusHUDWidget::HandleTargetingActiveChanged(bool bIsActive)
{
	SetVisibility(bIsActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UFocusHUDWidget::HandleSelectionChanged()
{
	const UTargetingComponent* Targeting = TargetingComponent.Get();
	if (!Targeting)
	{
		return;
	}

	const int32 Count = Targeting->GetSelectedTargets().Num();
	const int32 Max = Targeting->GetMaxSelectedTargets();

	CounterText->SetText(FText::Format(LOCTEXT("Counter", "{0} / {1}"), FText::AsNumber(Count), FText::AsNumber(Max)));
	CounterText->SetColorAndOpacity(Count >= Max ? CounterFullColor : CounterNormalColor);
}

void UFocusHUDWidget::UpdateMarker(UWidget* Marker, const AActor* Target) const
{
	if (!Marker)
	{
		return;
	}

	if (!Target)
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FVector WorldLocation = Target->GetActorLocation() + FVector(0, 0, MarkerHeightOffset);
	FVector2D ScreenPosition = FVector2D::ZeroVector;

	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), WorldLocation, ScreenPosition, false))
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Marker);
	if (!CanvasSlot)
	{
		return;
	}

	CanvasSlot->SetPosition(ScreenPosition);
	Marker->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UFocusHUDWidget::BuildMarkerPool(int32 Count)
{
	if (!SelectedMarkerClass)
	{
		UE_LOG(LogFocusHUD, Warning, TEXT("SelectedMarkerClass not set"));
		return;
	}
	if (SelectedMarkers.Num() > 0)
	{
		return;
	}
	for (int32 i = 0; i < Count; ++i)
	{
		UUserWidget* Marker = CreateWidget<UUserWidget>(this, SelectedMarkerClass);
		if (!Marker)
		{
			continue;
		}
		UCanvasPanelSlot* CanvasSlot = MarkerCanvas->AddChildToCanvas(Marker);
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetAutoSize(true);
		
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		SelectedMarkers.Add(Marker);
	}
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

#undef LOCTEXT_NAMESPACE



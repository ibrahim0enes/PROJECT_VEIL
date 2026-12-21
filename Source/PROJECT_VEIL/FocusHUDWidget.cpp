#include "FocusHUDWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "TargetingComponent.h"
#include "VeilGameplayTags.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextBlock.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Misc/App.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "FocusHUD"

DEFINE_LOG_CATEGORY_STATIC(LogFocusHUD, Log, All);

void UFocusHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	APawn* OwningPawn = GetOwningPlayerPawn();
	UTargetingComponent* Targeting = OwningPawn ? OwningPawn->FindComponentByClass<UTargetingComponent>() : nullptr;
	TargetingComponent = Targeting;
	SetVisibility(ESlateVisibility::Collapsed);
	if (!Targeting)
	{
		UE_LOG(LogFocusHUD, Warning, TEXT("No TargetingComponent found"));
		return;
	}

	CreateFocusEffect(OwningPawn);
	BuildMarkerPool(Targeting->GetMaxSelectedTargets());
	Targeting->OnTargetingActiveChanged.AddUniqueDynamic(this, &UFocusHUDWidget::HandleTargetingActiveChanged);
	Targeting->OnSelectionChanged.AddUniqueDynamic(this, &UFocusHUDWidget::HandleSelectionChanged);
	HandleSelectionChanged();
	HandleTargetingActiveChanged(Targeting->IsTargetingActive());
}

void UFocusHUDWidget::CreateFocusEffect(APawn* Pawn)
{
	// A transient layer keeps the existing camera and level settings intact.
	FocusEffect = NewObject<UPostProcessComponent>(Pawn, NAME_None, RF_Transient);
	FocusEffect->bUnbound = true;
	FocusEffect->bEnabled = false;
	FocusEffect->Priority = 100.f;
	FocusEffect->BlendWeight = 0.f;

	FPostProcessSettings& Settings = FocusEffect->Settings;
	Settings.bOverride_SceneColorTint = true;
	Settings.SceneColorTint = FLinearColor(.26f, .64f, 1.15f);
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(1, 1, 1, .32);
	Settings.bOverride_ColorGain = true;
	Settings.ColorGain = FVector4(.67, .94, 1.18, 1);
	Settings.bOverride_ColorOffset = true;
	Settings.ColorOffset = FVector4(0, .007, .028, 0);
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = .68f;
	FocusEffect->RegisterComponent();
}

void UFocusHUDWidget::HandleTargetingActiveChanged(bool bIsActive)
{
	bFocusActive = bIsActive;
	if (bIsActive)
	{
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		bShowAimFrame = false;
	}
}

void UFocusHUDWidget::UpdateFocusEffect()
{
	// Q fades in real time. Execution takes the screen immediately.
	const float Step = FApp::GetDeltaTime() / .18f;
	FocusAlpha = FMath::Clamp(FocusAlpha + (bFocusActive ? Step : -Step), 0.f, 1.f);
	if (!bFocusActive)
	{
		const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwningPlayerPawn());
		if (!TargetingComponent.IsValid() || (ASC && ASC->HasMatchingGameplayTag(VeilTags::State_Executing)))
		{
			FocusAlpha = 0.f;
		}
	}

	const float Weight = FMath::SmoothStep(0.f, 1.f, FocusAlpha);
	SetRenderOpacity(Weight);
	if (IsValid(FocusEffect))
	{
		FocusEffect->BlendWeight = Weight;
		FocusEffect->bEnabled = Weight > 0.f;
	}
	if (!bFocusActive && Weight <= 0.f)
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UFocusHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const UTargetingComponent* Targeting = TargetingComponent.Get();
	bFocusActive = Targeting && Targeting->IsTargetingActive();
	UpdateFocusEffect();
	if (!Targeting)
	{
		return;
	}

	UpdateAimFrame(Targeting->GetCurrentAimedTarget());
	const TArray<TObjectPtr<AActor>>& Selected = Targeting->GetSelectedTargets();
	for (int32 i = 0; i < SelectedMarkers.Num(); ++i)
	{
		UpdateMarker(SelectedMarkers[i], Selected.IsValidIndex(i) ? Selected[i].Get() : nullptr);
	}
}

void UFocusHUDWidget::HandleSelectionChanged()
{
	const UTargetingComponent* Targeting = TargetingComponent.Get();
	if (Targeting)
	{
		const bool bFull = Targeting->GetSelectedTargets().Num() >= Targeting->GetMaxSelectedTargets();
		CounterText->SetText(LOCTEXT("Title", "FOCUS"));
		CounterText->SetColorAndOpacity(bFull ? CounterFullColor : CounterNormalColor);
	}
}

void UFocusHUDWidget::UpdateAimFrame(const AActor* Target)
{
	bShowAimFrame = false;
	if (!bFocusActive || !IsValid(Target))
	{
		return;
	}

	FVector2D Top, Bottom;
	const FVector Origin = Target->GetActorLocation();
	const FVector Height(0, 0, 90);
	if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), Origin + Height, Top, false)
		&& UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), Origin - Height, Bottom, false))
	{
		AimCenter = FVector2f((Top + Bottom) * .5);
		const float HalfHeight = FMath::Clamp(float((Bottom - Top).Size()) * .55f, 36.f, 210.f);
		AimExtent = FVector2f(FMath::Max(27.f, HalfHeight * .55f), HalfHeight);
		bShowAimFrame = true;
	}
}

void UFocusHUDWidget::UpdateMarker(UWidget* Marker, const AActor* Target) const
{
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Marker);
	FVector2D ScreenPosition;
	if (CanvasSlot && IsValid(Target) && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		GetOwningPlayer(), Target->GetActorLocation() + FVector(0, 0, MarkerHeightOffset), ScreenPosition, false))
	{
		CanvasSlot->SetPosition(ScreenPosition - FVector2D(0, 26));
		Marker->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
	}
}

int32 UFocusHUDWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
	const UTargetingComponent* Targeting = TargetingComponent.Get();
	if (!Targeting || FocusAlpha <= 0.f)
	{
		return BaseLayer;
	}

	using FPoint = FVector2f;
	const FPoint Size(AllottedGeometry.GetLocalSize());
	const FPoint Center = Size * .5f;
	const FPaintGeometry Canvas = AllottedGeometry.ToPaintGeometry();
	const float Opacity = InWidgetStyle.GetColorAndOpacityTint().A;
	const FLinearColor Ink(.002f, .012f, .034f, .86f);
	const FLinearColor Ivory(.94f, .97f, 1.f);
	const FLinearColor Gold(1.f, .66f, .21f);
	const FLinearColor Aqua(.09f, 1.f, .94f);
	const auto& Selected = Targeting->GetSelectedTargets();
	const int32 Capacity = Targeting->GetMaxSelectedTargets();

	// Thin strokes with a dark edge stay visible against sky and stone.
	auto Line = [&](const TArray<FPoint>& Path, FLinearColor Color, float Width = 1.5f)
	{
		FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 2, Canvas, Path,
			ESlateDrawEffect::None, Ink.CopyWithNewOpacity(.74f * Opacity), true, Width + 2.5f);
		Color.A *= Opacity;
		FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 3, Canvas, Path,
			ESlateDrawEffect::None, Color, true, Width);
	};
	auto Diamond = [&](FPoint At, float Radius, FLinearColor Color, float Width = 1.5f)
	{
		const FPoint X(Radius, 0), Y(0, Radius);
		Line({At - Y, At + X, At + Y, At - X, At - Y}, Color, Width);
	};

	// Title ornaments and one pip per available selection slot.
	for (float Side : {-1.f, 1.f})
	{
		const FPoint Start(Center.X + Side * 76.f, 56.f);
		Line({Start, Start + FPoint(Side * 84.f, 0)}, Gold, 1.f);
		Diamond(Start + FPoint(Side * 91.f, 0), 4.f, Gold);
	}
	for (int32 Index = 0; Index < Capacity; ++Index)
	{
		const FPoint At(Center.X + (Index - (Capacity - 1) * .5f) * 32.f, 98.f);
		const bool bFilled = Index < Selected.Num();
		Diamond(At, 10.f, bFilled ? Gold : Ivory);
		if (bFilled)
		{
			Diamond(At, 3.5f, Gold, 5.f);
		}
	}

	// AimMarker supplies the white center. The four corners track the aimed character.
	for (float X : {-1.f, 1.f})
	{
		for (float Y : {-1.f, 1.f})
		{
			Line({Center + FPoint(10 * X, 0), Center + FPoint(6 * X, 4 * Y)}, Ivory);
			if (bShowAimFrame)
			{
				const FPoint Corner = AimCenter + FPoint(X, Y) * AimExtent;
				Line({Corner - FPoint(X * 14, 0), Corner, Corner - FPoint(0, Y * 14)}, Aqua, 2.5f);
			}
		}
	}
	for (UUserWidget* Marker : SelectedMarkers)
	{
		if (Marker->IsVisible())
		{
			const FPoint At(UWidgetLayoutLibrary::SlotAsCanvasSlot(Marker)->GetPosition());
			Diamond(At, 14.f, Gold, 2.f);
			Line({At + FPoint(-6, 14), At + FPoint(0, 20), At + FPoint(6, 14)}, Ivory, 2.f);
		}
	}

	// Local Slate units follow the same DPI scale as the projected widgets.
	FSlateDrawElement::MakeGradient(OutDrawElements, BaseLayer + 1, Canvas,
		{FSlateGradientStop(FPoint(0, Size.Y - 176), Ink.CopyWithNewOpacity(0)),
		 FSlateGradientStop(FPoint(0, Size.Y), Ink.CopyWithNewOpacity(.86f * Opacity))}, Orient_Horizontal);

	const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 14);
	Font.LetterSpacing = 80;
	auto Label = [&](FPoint At, const FText& Value, FLinearColor Color)
	{
		const FPoint Extent(Measure->Measure(Value, Font));
		const FPaintGeometry Rect = AllottedGeometry.ToPaintGeometry(Extent, FSlateLayoutTransform(At - Extent * .5f));
		Color.A *= Opacity;
		FSlateDrawElement::MakeText(OutDrawElements, BaseLayer + 4, Rect, Value, Font, ESlateDrawEffect::None, Color);
	};
	auto Hint = [&](float Offset, float HalfWidth, const FText& Key, const FText& Action, FLinearColor Color)
	{
		const FPoint At(Center.X + Offset, Size.Y - 66.f);
		const FPoint X(HalfWidth, 0), Y(0, 17);
		Line({At - X - Y, At + X - Y, At + X + Y, At - X + Y, At - X - Y}, Color, 1.f);
		Label(At, Key, Color);
		Label(At + FPoint(HalfWidth + 58, 0), Action, Color);
	};
	const bool bMarked = Selected.Contains(Targeting->GetCurrentAimedTarget());
	Hint(-231, 31, LOCTEXT("Mouse", "LMB"), bMarked ? LOCTEXT("Remove", "UNMARK") : LOCTEXT("Add", "MARK"), Ivory);
	Hint(-57, 17, LOCTEXT("ExecuteKey", "E"), LOCTEXT("Execute", "EXECUTE"),
		Selected.IsEmpty() ? Ivory.CopyWithNewOpacity(.5f) : Gold);
	Hint(119, 17, LOCTEXT("CancelKey", "Q"), LOCTEXT("Cancel", "CANCEL"), Ivory);
	return BaseLayer + 4;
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
		CanvasSlot->SetSize(FVector2D(13, 13));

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
	if (IsValid(FocusEffect))
	{
		FocusEffect->DestroyComponent();
	}
	FocusEffect = nullptr;
	bFocusActive = false;
	FocusAlpha = 0.f;
	Super::NativeDestruct();

}

#undef LOCTEXT_NAMESPACE

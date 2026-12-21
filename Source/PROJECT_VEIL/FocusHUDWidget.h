// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FocusHUDWidget.generated.h"

class UCanvasPanel;
class UPostProcessComponent;
class UTextBlock;
class UTargetingComponent;


UCLASS(Abstract)
class PROJECT_VEIL_API UFocusHUDWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeDestruct() override;
	
	virtual void NativeConstruct() override;
	
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MarkerCanvas;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CounterText;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> AimMarker;
	
	/** Counter color while selection has room. */
	UPROPERTY(EditDefaultsOnly, Category = "Focus HUD")
	FSlateColor CounterNormalColor = FSlateColor(FLinearColor::White);

	/** Counter color when selection is full. */
	UPROPERTY(EditDefaultsOnly, Category = "Focus HUD")
	FSlateColor CounterFullColor = FSlateColor(FLinearColor(1.0f, 0.5f, 0.0f));
	
	/** Height above the target's origin where markers are placed. */
	UPROPERTY(EditDefaultsOnly, Category = "Focus HUD", meta = (Units = "cm"))
	float MarkerHeightOffset = 100.0f;
	
	/** "Widget class used for each selection marker in the pool." */
	UPROPERTY(EditDefaultsOnly, Category = "Focus HUD")
	TSubclassOf<UUserWidget> SelectedMarkerClass;
	
	
private:
	UFUNCTION()
	void HandleTargetingActiveChanged(bool bIsActive);
	
	UFUNCTION()
	void HandleSelectionChanged();
	
	void CreateFocusEffect(APawn* Pawn);
	void UpdateFocusEffect();
	void UpdateAimFrame(const AActor* Target);
	void UpdateMarker(UWidget* Marker, const AActor* Target) const;

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> FocusEffect;

	float FocusAlpha = 0.f;
	bool bFocusActive = false;
	bool bShowAimFrame = false;
	FVector2f AimCenter = FVector2f::ZeroVector;
	FVector2f AimExtent = FVector2f::ZeroVector;
	
	void BuildMarkerPool(int32 Count);
	
	UPROPERTY()
	TArray<TObjectPtr<UUserWidget>> SelectedMarkers;
	
	TWeakObjectPtr<UTargetingComponent> TargetingComponent;
};

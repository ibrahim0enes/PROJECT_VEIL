// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FocusHUDWidget.generated.h"

/**
 * 
 */

class UCanvasPanel;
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
	
	/** Projects Target onto the screen and moves Marker there. Hides Marker if Target is invalid or behind the camera. */
	void UpdateMarker(UWidget* Marker, const AActor* Target) const;
	
	void BuildMarkerPool(int32 Count);
	
	UPROPERTY()
	TArray<TObjectPtr<UUserWidget>> SelectedMarkers;
	
	TWeakObjectPtr<UTargetingComponent> TargetingComponent;
};

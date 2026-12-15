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
	
private:
	UFUNCTION()
	void HandleTargetingActiveChanged(bool bIsActive);
	
	UFUNCTION()
	void HandleSelectionChanged();
	
	TWeakObjectPtr<UTargetingComponent> TargetingComponent;
};

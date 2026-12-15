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
	
private:
	UFUNCTION()
	void HandleTargetingActiveChanged(bool bIsActive);
	
	UFUNCTION()
	void HandleSelectionChanged();
	
	TWeakObjectPtr<UTargetingComponent> TargetingComponent;
};

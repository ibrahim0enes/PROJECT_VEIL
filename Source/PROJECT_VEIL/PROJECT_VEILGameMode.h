// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PROJECT_VEILGameMode.generated.h"

/**
 *  Simple GameMode for a third person game
 */
UCLASS(abstract)
class APROJECT_VEILGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	
	/** Constructor */
	APROJECT_VEILGameMode();
};




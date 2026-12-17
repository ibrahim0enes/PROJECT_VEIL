#pragma once

#include "NativeGameplayTags.h"

namespace VeilTags
{
	//  Ability ID
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Focus);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_FocusExecution);
	
	// States
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Focus);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Executing);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Neutralized);
	
	// Events
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Focus_Mark);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Focus_Execute);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Focus_Hit);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Camera_Arrived);


	
}

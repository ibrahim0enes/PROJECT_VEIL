#include "VeilGameplayTags.h"

namespace VeilTags
{
	// Ability kimlikleri
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Focus, "Ability.Focus", "Identifies the Focus selection ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_FocusExecution, "Ability.FocusExecution", "Identifies the Focus execution sequence ability");
	
	// Durumlar
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Focus, "State.Focus", "Player is in Focus mode");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Executing, "State.Executing", "Player is executing selected targets");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Neutralized, "State.Neutralized", "NPC has been neutralized");
}

#include "VeilGameplayTags.h"

namespace VeilTags
{
	// Ability ID
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Focus, "Ability.Focus", "Identifies the Focus selection ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_FocusExecution, "Ability.FocusExecution", "Identifies the Focus execution sequence ability");
	
	// States
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Focus, "State.Focus", "Player is in Focus mode");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Executing, "State.Executing", "Player is executing selected targets");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Neutralized, "State.Neutralized", "NPC has been neutralized");
	
	// Events
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Focus_Mark, "Event.Focus.Mark", "Player requests to mark the aimed target during Focus");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Focus_Execute, "Event.Focus.Execute", "Player requests to execute selected targets");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Focus_Hit, "Event.Focus.Hit", "Sent by anim notify at the impact frame of the attack montage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Camera_Arrived, "Event.Camera.Arrived", "Sent by ExecutionCamera when a timed travel finishes.");

}

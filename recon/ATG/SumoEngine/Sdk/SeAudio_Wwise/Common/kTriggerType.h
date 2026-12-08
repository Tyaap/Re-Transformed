#pragma once
// When an audio event definition plays its event (the "TriggerType" attribute of SeAudio_Wwise_Event_DefinitionNode).
enum kTriggerType
{
	kTriggerType_None = 0,
	kTriggerType_PlayOnStartUp = 1,
	kTriggerType_GameEventTrigger = 2,
	kTriggerType_CollisionTrigger = 3,
};

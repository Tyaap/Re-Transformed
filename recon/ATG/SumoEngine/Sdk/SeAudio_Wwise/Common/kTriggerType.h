#pragma once
// Hand-written. When an audio event definition plays its event (SeAudio_Wwise_Event_DefinitionNode
// +0xFC, the "TriggerType" attribute). Names and values from g_SeAudio_TriggerTypeNames 0x00AF0010.
enum kTriggerType
{
	kTriggerType_None = 0,
	kTriggerType_PlayOnStartUp = 1,
	kTriggerType_GameEventTrigger = 2,
	kTriggerType_CollisionTrigger = 3,
};

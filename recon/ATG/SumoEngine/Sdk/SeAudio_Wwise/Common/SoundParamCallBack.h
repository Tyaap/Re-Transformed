#pragma once
// Hand-written: the Wwise callback object a parameter control instance makes in its constructor
// (SeAudio_Wwise_ParamControl_InstanceNode, kept in the node): 8 bytes, a vtable (the shared callback
// destructor, then an empty OnCallBack), the node in the word after it.
// Known: the vtable next to SoundEventCallBack, the event node's own callback (SeAudio_Wwise_EventCallBack
// here). Guessed: m_pNode's name. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SeAudio_Wwise_ParamControl_InstanceNode;

class SoundParamCallBack : public SlAudio_WwiseCallBackObject
{
public:
	SoundParamCallBack() : m_pNode(0) {}
	virtual void OnCallBack(unsigned int, int, unsigned int*, float*) {}

	SeAudio_Wwise_ParamControl_InstanceNode* m_pNode;     // +0x4
};

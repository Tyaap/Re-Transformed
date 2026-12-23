#pragma once
// The Wwise callback object a parameter control instance makes in its constructor and once it is
// read from a file (SeAudio_Wwise_ParamControl_InstanceNode, kept in the node).
// Guessed: m_pNode's name.
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SeAudio_Wwise_ParamControl_InstanceNode;

class SoundParamCallBack : public SlAudio_WwiseCallBackObject
{
public:
	SoundParamCallBack() : m_pNode(0) {}
	virtual void OnCallBack(unsigned int, int, unsigned int*, float*) {}

	SeAudio_Wwise_ParamControl_InstanceNode* m_pNode; // +0x4
};

#pragma once
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SeAudio_Wwise_ParamControl_InstanceNode;

class SeAudio_Wwise_ParamControlCallBack : public SlAudio_WwiseCallBackObject
{
public:
	SeAudio_Wwise_ParamControlCallBack() : m_pNode(0) {}
	void OnCallBack(unsigned int, int, unsigned int*, float*) {}

	SeAudio_Wwise_ParamControl_InstanceNode* m_pNode; // +0x4
};

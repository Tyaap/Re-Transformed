// The SE_RTTI registrations of SeAudio_Wwise_Event_Volume.cpp.

#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAudio_Wwise_Event_Volume_InstanceNode::m_SE_RTTI("SeAudio_Wwise_Event_Volume_InstanceNode", &SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI, "SeAudio_Wwise_Event_Volume_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Event_Volume_InstanceNode), 400, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Event_Volume_InstanceNode>, &SePlacementNew<SeAudio_Wwise_Event_Volume_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Event_Volume_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Event_Volume_InstanceNode>);  // 0x00EA4F78

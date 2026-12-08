// The SE_RTTI registrations of SeAudio_Wwise_Attributes.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"

SE_RTTI SeAudio_Wwise_Event_Volume_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_Event_Volume_DefinitionNode", &SeAudio_Wwise_Event_DefinitionNode::m_SE_RTTI, "SeAudio_Wwise_Event_Volume_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Event_Volume_DefinitionNode), 304, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Event_Volume_DefinitionNode>, &SePlacementNew<SeAudio_Wwise_Event_Volume_DefinitionNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Event_Volume_DefinitionNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Event_Volume_DefinitionNode>);  // 0x00EAFCD8

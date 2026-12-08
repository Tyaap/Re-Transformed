// The SE_RTTI registrations of SeAudio_Wwise_Event_Node.cpp.

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeAudio_Wwise_Event_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_Event_DefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeAudio_Wwise_Event_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Event_DefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Event_DefinitionNode>, &SePlacementNew<SeAudio_Wwise_Event_DefinitionNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Event_DefinitionNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Event_DefinitionNode>);  // 0x00EA4D18
SE_RTTI SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI("SeAudio_Wwise_Event_InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeAudio_Wwise_Event_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Event_InstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Event_InstanceNode>, &SePlacementNew<SeAudio_Wwise_Event_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Event_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Event_InstanceNode>);  // 0x00EB2C58

// The SE_RTTI registrations of SeAudio_Wwise_Environment_Node.cpp.

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAudio_Wwise_Environment_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_Environment_DefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeAudio_Wwise_Environment_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Environment_DefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Environment_DefinitionNode>, &SePlacementNew<SeAudio_Wwise_Environment_DefinitionNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Environment_DefinitionNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Environment_DefinitionNode>);  // 0x00EA3C70
SE_RTTI SeAudio_Wwise_Environment_InstanceNode::m_SE_RTTI("SeAudio_Wwise_Environment_InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeAudio_Wwise_Environment_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Environment_InstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Environment_InstanceNode>, &SePlacementNew<SeAudio_Wwise_Environment_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Environment_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Environment_InstanceNode>);  // 0x00EA9DD8

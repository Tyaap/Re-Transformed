// The SE_RTTI registrations of SeAudio_Wwise_Listener_Node.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"

SE_RTTI SeAudio_Wwise_Listener_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_Listener_DefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeAudio_Wwise_Listener_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Listener_DefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Listener_DefinitionNode>, &SePlacementNew<SeAudio_Wwise_Listener_DefinitionNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Listener_DefinitionNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Listener_DefinitionNode>);  // 0x00EAF358
SE_RTTI SeAudio_Wwise_Listener_InstanceNode::m_SE_RTTI("SeAudio_Wwise_Listener_InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeAudio_Wwise_Listener_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_Listener_InstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_Listener_InstanceNode>, &SePlacementNew<SeAudio_Wwise_Listener_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_Listener_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_Listener_InstanceNode>);  // 0x00EA4858

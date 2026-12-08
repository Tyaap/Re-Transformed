// The SE_RTTI registrations of SeAudio_Event_ParamControl.cpp.

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeAudio_Wwise_ParamControl_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_ParamControl_DefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeAudio_Wwise_ParamControl_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_ParamControl_DefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject< SeAudio_Wwise_ParamControl_DefinitionNode>, &SePlacementNew< SeAudio_Wwise_ParamControl_DefinitionNode>, &RttiSlRegisterHandler< SeAudio_Wwise_ParamControl_DefinitionNode>, &RttiOnCreateObjectFromFile< SeAudio_Wwise_ParamControl_DefinitionNode>);  // 0x00EAA4F8
SE_RTTI SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI("SeAudio_Wwise_ParamControl_InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeAudio_Wwise_ParamControl_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAudio_Wwise_ParamControl_InstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_ParamControl_InstanceNode>, &SePlacementNew<SeAudio_Wwise_ParamControl_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_ParamControl_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_ParamControl_InstanceNode>);  // 0x00EAD6D8

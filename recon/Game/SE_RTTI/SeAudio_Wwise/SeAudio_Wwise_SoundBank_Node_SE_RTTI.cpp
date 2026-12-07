// The SE_RTTI registrations of SeAudio_Wwise_SoundBank_Node.cpp.

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_SoundBank_Node.h"

#include "SeSceneGraph/Common/SeTransform.h"

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAudio_Wwise_SoundBank_DefinitionNode::m_SE_RTTI("SeAudio_Wwise_SoundBank_DefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeAudio_Wwise_SoundBank_DefinitionNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_SoundBank_DefinitionNode>, &SePlacementNew<SeAudio_Wwise_SoundBank_DefinitionNode>, &RttiSlRegisterHandler<SeAudio_Wwise_SoundBank_DefinitionNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_SoundBank_DefinitionNode>);  // 0x00EA9B78
SE_RTTI SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI("SeAudio_Wwise_SoundBank_InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeAudio_Wwise_SoundBank_InstanceNode", reinterpret_cast<SeManagerBase**>(&SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON), 0x1C0, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeAudio_Wwise_SoundBank_InstanceNode>, &SePlacementNew<SeAudio_Wwise_SoundBank_InstanceNode>, &RttiSlRegisterHandler<SeAudio_Wwise_SoundBank_InstanceNode>, &RttiOnCreateObjectFromFile<SeAudio_Wwise_SoundBank_InstanceNode>);  // 0x00EA24B0

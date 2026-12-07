// The SE_RTTI registrations of SeToneMappingNode.cpp.

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeToneMappingNode_Attributes.h"
#include "SePostFx/Common/SeToneMappingNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeToneMappingDefinitionNode::m_SE_RTTI("SeToneMappingDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeToneMappingDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), 0x80, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeToneMappingDefinitionNode>, &SePlacementNew<SeToneMappingDefinitionNode>, &RttiSlRegisterHandler<SeToneMappingDefinitionNode>, &RttiOnCreateObjectFromFile<SeToneMappingDefinitionNode>);  // 0x00E9AF18
SE_RTTI SeToneMappingInstanceNode::m_SE_RTTI("SeToneMappingInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeToneMappingInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), 0xB0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeToneMappingInstanceNode>, &SePlacementNew<SeToneMappingInstanceNode>, &RttiSlRegisterHandler<SeToneMappingInstanceNode>, &RttiOnCreateObjectFromFile<SeToneMappingInstanceNode>);  // 0x00E9ECE8

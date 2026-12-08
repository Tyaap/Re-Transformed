// The SE_RTTI registrations of SeToneMappingRefNode.cpp.

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeToneMappingRefNode.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"

SE_RTTI SeToneMappingRefDefinitionNode::m_SE_RTTI("SeToneMappingRefDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeToneMappingRefDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeToneMappingRefDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeToneMappingRefDefinitionNode>, &SePlacementNew<SeToneMappingRefDefinitionNode>, &RttiSlRegisterHandler<SeToneMappingRefDefinitionNode>, &RttiOnCreateObjectFromFile<SeToneMappingRefDefinitionNode>);  // 0x00EBE108
SE_RTTI SeToneMappingRefInstanceNode::m_SE_RTTI("SeToneMappingRefInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeToneMappingRefInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeToneMappingRefInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeToneMappingRefInstanceNode>, &SePlacementNew<SeToneMappingRefInstanceNode>, &RttiSlRegisterHandler<SeToneMappingRefInstanceNode>, &RttiOnCreateObjectFromFile<SeToneMappingRefInstanceNode>);  // 0x00EA83B8

// The SE_RTTI registrations of SeTransform.cpp.

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeTransformManager::m_SE_RTTI("SeTransformManager", &SeManagerBase::m_SE_RTTI, "SeTransformManager", reinterpret_cast<SeManagerBase**>(&SeTransformManager::ms_pSE_RTTI_SINGLETON), sizeof(SeTransformManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeTransformManager>, &SePlacementNew<SeTransformManager>, &RttiSlRegisterHandler<SeTransformManager>, &RttiOnCreateObjectFromFile<SeTransformManager>);  // 0x00EBB8A8
SE_RTTI SeDefinitionTransformNode::m_SE_RTTI("SeDefinitionTransformNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionTransformNode", reinterpret_cast<SeManagerBase**>(&SeTransformManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionTransformNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTransformNode>, &SePlacementNew<SeDefinitionTransformNode>, &RttiSlRegisterHandler<SeDefinitionTransformNode>, &RttiOnCreateObjectFromFile<SeDefinitionTransformNode>);  // 0x00EAC638
SE_RTTI SeInstanceTransformNode::m_SE_RTTI("SeInstanceTransformNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceTransformNode", reinterpret_cast<SeManagerBase**>(&SeTransformManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceTransformNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTransformNode>, &SePlacementNew<SeInstanceTransformNode>, &RttiSlRegisterHandler<SeInstanceTransformNode>, &RttiOnCreateObjectFromFile<SeInstanceTransformNode>);  // 0x00EBDEA8

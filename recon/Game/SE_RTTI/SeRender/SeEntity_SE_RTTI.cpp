// The SE_RTTI registrations of SeEntity.cpp.

#include "SeRender/Common/SeEntity.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeEntityManager::m_SE_RTTI("SeEntityManager", &SeManagerBase::m_SE_RTTI, "SeEntityManager", (&SeEntityManager::ms_pSE_RTTI_SINGLETON), sizeof(SeEntityManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeEntityManager>, &SePlacementNew<SeEntityManager>, &RttiSlRegisterHandler<SeEntityManager>, &RttiOnCreateObjectFromFile<SeEntityManager>);  // 0x00E9B178
SE_RTTI SeDefinitionEntityNode::m_SE_RTTI("SeDefinitionEntityNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionEntityNode", reinterpret_cast<SeManagerBase**>(&SeEntityManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionEntityNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionEntityNode>, &SePlacementNew<SeDefinitionEntityNode>, &RttiSlRegisterHandler<SeDefinitionEntityNode>, &RttiOnCreateObjectFromFile<SeDefinitionEntityNode>);  // 0x00EB2798
SE_RTTI SeInstanceEntityNode::m_SE_RTTI("SeInstanceEntityNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceEntityNode", reinterpret_cast<SeManagerBase**>(&SeEntityManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceEntityNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceEntityNode>, &SePlacementNew<SeInstanceEntityNode>, &RttiSlRegisterHandler<SeInstanceEntityNode>, &RttiOnCreateObjectFromFile<SeInstanceEntityNode>);  // 0x00E9D9E8

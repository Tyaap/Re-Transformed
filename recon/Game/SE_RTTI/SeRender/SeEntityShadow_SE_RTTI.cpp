// The SE_RTTI registrations of SeEntityShadow.cpp.

#include "SeRender/Common/SeEntityShadow.h"
#include "SeRender/Common/SeEntityShadowManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeEntityShadowManager::m_SE_RTTI("SeEntityShadowManager", &SeManagerBase::m_SE_RTTI, "SeEntityShadowManager", reinterpret_cast<SeManagerBase**>(&SeEntityShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeEntityShadowManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeEntityShadowManager>, &SePlacementNew<SeEntityShadowManager>, &RttiSlRegisterHandler<SeEntityShadowManager>, &RttiOnCreateObjectFromFile<SeEntityShadowManager>);  // 0x00EACD58
SE_RTTI SeDefinitionEntityShadowNode::m_SE_RTTI("SeDefinitionEntityShadowNode", &SeDefinitionEntityNode::m_SE_RTTI, "SeDefinitionEntityShadowNode", reinterpret_cast<SeManagerBase**>(&SeEntityShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionEntityShadowNode), 224, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionEntityShadowNode>, &SePlacementNew<SeDefinitionEntityShadowNode>, &RttiSlRegisterHandler<SeDefinitionEntityShadowNode>, &RttiOnCreateObjectFromFile<SeDefinitionEntityShadowNode>);  // 0x00E9ACB8
SE_RTTI SeInstanceEntityShadowNode::m_SE_RTTI("SeInstanceEntityShadowNode", &SeInstanceEntityNode::m_SE_RTTI, "SeInstanceEntityShadowNode", reinterpret_cast<SeManagerBase**>(&SeEntityShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceEntityShadowNode), 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceEntityShadowNode>, &SePlacementNew<SeInstanceEntityShadowNode>, &RttiSlRegisterHandler<SeInstanceEntityShadowNode>, &RttiOnCreateObjectFromFile<SeInstanceEntityShadowNode>);  // 0x00EA0248

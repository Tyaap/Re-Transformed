// The SE_RTTI registrations of SeShadow.cpp.

#include "SeRender/Common/SeDefinitionShadowNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeShadow.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeShadowManager::m_SE_RTTI("SeShadowManager", &SeManagerBase::m_SE_RTTI, "SeShadowManager", reinterpret_cast<SeManagerBase**>(&SeShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeShadowManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeShadowManager>, &SePlacementNew<SeShadowManager>, &RttiSlRegisterHandler<SeShadowManager>, &RttiOnCreateObjectFromFile<SeShadowManager>);  // 0x00EB3F60
SE_RTTI SeDefinitionShadowNode::m_SE_RTTI("SeDefinitionShadowNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionShadowNode", reinterpret_cast<SeManagerBase**>(&SeShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionShadowNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionShadowNode>, &SePlacementNew<SeDefinitionShadowNode>, &RttiSlRegisterHandler<SeDefinitionShadowNode>, &RttiOnCreateObjectFromFile<SeDefinitionShadowNode>);  // 0x00E9E108
SE_RTTI SeInstanceShadowNode::m_SE_RTTI("SeInstanceShadowNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceShadowNode", reinterpret_cast<SeManagerBase**>(&SeShadowManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceShadowNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceShadowNode>, &SePlacementNew<SeInstanceShadowNode>, &RttiSlRegisterHandler<SeInstanceShadowNode>, &RttiOnCreateObjectFromFile<SeInstanceShadowNode>);  // 0x00E9B3E0

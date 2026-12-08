// The SE_RTTI registrations of SeLight.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeLight.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeLightManager::m_SE_RTTI("SeLightManager", &SeManagerBase::m_SE_RTTI, "SeLightManager", reinterpret_cast<SeManagerBase**>(&SeLightManager::ms_pSE_RTTI_SINGLETON), sizeof(SeLightManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeLightManager>, &SePlacementNew<SeLightManager>, &RttiSlRegisterHandler<SeLightManager>, &RttiOnCreateObjectFromFile<SeLightManager>);  // 0x00EB54D0
SE_RTTI SeDefinitionLightNode::m_SE_RTTI("SeDefinitionLightNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionLightNode", reinterpret_cast<SeManagerBase**>(&SeLightManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionLightNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionLightNode>, &SePlacementNew<SeDefinitionLightNode>, &RttiSlRegisterHandler<SeDefinitionLightNode>, &RttiOnCreateObjectFromFile<SeDefinitionLightNode>);  // 0x00EB5E50
SE_RTTI SeInstanceLightNode::m_SE_RTTI("SeInstanceLightNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceLightNode", reinterpret_cast<SeManagerBase**>(&SeLightManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceLightNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceLightNode>, &SePlacementNew<SeInstanceLightNode>, &RttiSlRegisterHandler<SeInstanceLightNode>, &RttiOnCreateObjectFromFile<SeInstanceLightNode>);  // 0x00EA8D38

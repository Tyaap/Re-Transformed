// The SE_RTTI registrations of SeLocator.cpp.

#include "SeSceneGraph/Common/SeLocator.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeLocatorManager::m_SE_RTTI("SeLocatorManager", &SeManagerBase::m_SE_RTTI, "SeLocatorManager", reinterpret_cast<SeManagerBase**>(&SeLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeLocatorManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeLocatorManager>, &SePlacementNew<SeLocatorManager>, &RttiSlRegisterHandler<SeLocatorManager>, &RttiOnCreateObjectFromFile<SeLocatorManager>);  // 0x00EAE518
SE_RTTI SeDefinitionLocatorNode::m_SE_RTTI("SeDefinitionLocatorNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionLocatorNode", reinterpret_cast<SeManagerBase**>(&SeLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionLocatorNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionLocatorNode>, &SePlacementNew<SeDefinitionLocatorNode>, &RttiSlRegisterHandler<SeDefinitionLocatorNode>, &RttiOnCreateObjectFromFile<SeDefinitionLocatorNode>);  // 0x00EA6E58
SE_RTTI SeInstanceLocatorNode::m_SE_RTTI("SeInstanceLocatorNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceLocatorNode", reinterpret_cast<SeManagerBase**>(&SeLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceLocatorNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceLocatorNode>, &SePlacementNew<SeInstanceLocatorNode>, &RttiSlRegisterHandler<SeInstanceLocatorNode>, &RttiOnCreateObjectFromFile<SeInstanceLocatorNode>);  // 0x00EBD068

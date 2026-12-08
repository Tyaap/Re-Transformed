// The SE_RTTI registrations of SeAnimatorLocator.cpp.

#include "SeAnimation/Common/SeAnimatorLocatorManager.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAnimatorLocatorManager::m_SE_RTTI("SeAnimatorLocatorManager", &SeManagerBase::m_SE_RTTI, "SeAnimatorLocatorManager", reinterpret_cast<SeManagerBase**>(&SeAnimatorLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAnimatorLocatorManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeAnimatorLocatorManager>, &SePlacementNew<SeAnimatorLocatorManager>, &RttiSlRegisterHandler<SeAnimatorLocatorManager>, &RttiOnCreateObjectFromFile<SeAnimatorLocatorManager>);  // 0x00E9F408
SE_RTTI SeDefinitionAnimatorLocatorNode::m_SE_RTTI("SeDefinitionAnimatorLocatorNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionAnimatorLocatorNode", reinterpret_cast<SeManagerBase**>(&SeAnimatorLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionAnimatorLocatorNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionAnimatorLocatorNode>, &SePlacementNew<SeDefinitionAnimatorLocatorNode>, &RttiSlRegisterHandler<SeDefinitionAnimatorLocatorNode>, &RttiOnCreateObjectFromFile<SeDefinitionAnimatorLocatorNode>);  // 0x00EB2078
SE_RTTI SeInstanceAnimatorLocatorNode::m_SE_RTTI("SeInstanceAnimatorLocatorNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceAnimatorLocatorNode", reinterpret_cast<SeManagerBase**>(&SeAnimatorLocatorManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceAnimatorLocatorNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceAnimatorLocatorNode>, &SePlacementNew<SeInstanceAnimatorLocatorNode>, &RttiSlRegisterHandler<SeInstanceAnimatorLocatorNode>, &RttiOnCreateObjectFromFile<SeInstanceAnimatorLocatorNode>);  // 0x00E9DC48

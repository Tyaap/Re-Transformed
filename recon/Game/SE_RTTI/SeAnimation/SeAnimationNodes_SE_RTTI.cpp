// The SE_RTTI registrations of SeAnimationNodes.cpp.

#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAnimation/Common/SeAnimationManager.h"

SE_RTTI SeInstanceAnimatorNode::m_SE_RTTI("SeInstanceAnimatorNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceAnimatorNode", reinterpret_cast<SeManagerBase**>(&SeAnimationManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceAnimatorNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceAnimatorNode>, &SePlacementNew<SeInstanceAnimatorNode>, &RttiSlRegisterHandler<SeInstanceAnimatorNode>, &RttiOnCreateObjectFromFile<SeInstanceAnimatorNode>);  // 0x00EA4130
SE_RTTI SeDefinitionAnimatorNode::m_SE_RTTI("SeDefinitionAnimatorNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionAnimatorNode", reinterpret_cast<SeManagerBase**>(&SeAnimationManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionAnimatorNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionAnimatorNode>, &SePlacementNew<SeDefinitionAnimatorNode>, &RttiSlRegisterHandler<SeDefinitionAnimatorNode>, &RttiOnCreateObjectFromFile<SeDefinitionAnimatorNode>);  // 0x00EA04A8

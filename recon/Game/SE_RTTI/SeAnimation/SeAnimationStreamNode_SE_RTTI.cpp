// The SE_RTTI registrations of SeAnimationStreamNode.cpp.

#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeAnimation/Common/SeAnimationManager.h"

SE_RTTI SeDefinitionAnimationStreamNode::m_SE_RTTI("SeDefinitionAnimationStreamNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionAnimationStreamNode", reinterpret_cast<SeManagerBase**>(&SeAnimationManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionAnimationStreamNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionAnimationStreamNode>, &SePlacementNew<SeDefinitionAnimationStreamNode>, &RttiSlRegisterHandler<SeDefinitionAnimationStreamNode>, &RttiOnCreateObjectFromFile<SeDefinitionAnimationStreamNode>);  // 0x00EA9458
SE_RTTI SeInstanceAnimationStreamNode::m_SE_RTTI("SeInstanceAnimationStreamNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceAnimationStreamNode", reinterpret_cast<SeManagerBase**>(&SeAnimationManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceAnimationStreamNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceAnimationStreamNode>, &SePlacementNew<SeInstanceAnimationStreamNode>, &RttiSlRegisterHandler<SeInstanceAnimationStreamNode>, &RttiOnCreateObjectFromFile<SeInstanceAnimationStreamNode>);  // 0x00EBD9E8

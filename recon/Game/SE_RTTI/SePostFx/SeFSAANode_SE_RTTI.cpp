// The SE_RTTI registrations of SeFSAANode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeFSAANode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeFSAADefinitionNode::m_SE_RTTI("SeFSAADefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeFSAADefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFSAADefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeFSAADefinitionNode>, &SePlacementNew<SeFSAADefinitionNode>, &RttiSlRegisterHandler<SeFSAADefinitionNode>, &RttiOnCreateObjectFromFile<SeFSAADefinitionNode>);  // 0x00EB7150
SE_RTTI SeFSAAInstanceNode::m_SE_RTTI("SeFSAAInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeFSAAInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFSAAInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeFSAAInstanceNode>, &SePlacementNew<SeFSAAInstanceNode>, &RttiSlRegisterHandler<SeFSAAInstanceNode>, &RttiOnCreateObjectFromFile<SeFSAAInstanceNode>);  // 0x00EB8920

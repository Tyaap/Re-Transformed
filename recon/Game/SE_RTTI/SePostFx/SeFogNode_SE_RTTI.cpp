// The SE_RTTI registrations of SeFogNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeFogNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeFogDefinitionNode::m_SE_RTTI("SeFogDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeFogDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFogDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeFogDefinitionNode>, &SePlacementNew<SeFogDefinitionNode>, &RttiSlRegisterHandler<SeFogDefinitionNode>, &RttiOnCreateObjectFromFile<SeFogDefinitionNode>);  // 0x00EB81F8
SE_RTTI SeFogInstanceNode::m_SE_RTTI("SeFogInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeFogInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFogInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeFogInstanceNode>, &SePlacementNew<SeFogInstanceNode>, &RttiSlRegisterHandler<SeFogInstanceNode>, &RttiOnCreateObjectFromFile<SeFogInstanceNode>);  // 0x00EAE058

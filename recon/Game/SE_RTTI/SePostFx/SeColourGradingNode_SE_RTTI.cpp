// The SE_RTTI registrations of SeColourGradingNode.cpp.

#include "SePostFx/Common/SeColourGradingNode_Attributes.h"
#include "SePostFx/Common/SeColourGradingNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeColourGradingDefinitionNode::m_SE_RTTI("SeColourGradingDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeColourGradingDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeColourGradingDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeColourGradingDefinitionNode>, &SePlacementNew<SeColourGradingDefinitionNode>, &RttiSlRegisterHandler<SeColourGradingDefinitionNode>, &RttiOnCreateObjectFromFile<SeColourGradingDefinitionNode>);  // 0x00EBA0E0
SE_RTTI SeColourGradingInstanceNode::m_SE_RTTI("SeColourGradingInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeColourGradingInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeColourGradingInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeColourGradingInstanceNode>, &SePlacementNew<SeColourGradingInstanceNode>, &RttiSlRegisterHandler<SeColourGradingInstanceNode>, &RttiOnCreateObjectFromFile<SeColourGradingInstanceNode>);  // 0x00EB4B50

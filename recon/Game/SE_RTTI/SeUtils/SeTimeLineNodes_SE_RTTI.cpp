// The SE_RTTI registrations of SeTimeLineNodes.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeUtils/Common/SeDefinitionTimelineNode.h"

SE_RTTI SeDefinitionTimelineNode::m_SE_RTTI("SeDefinitionTimelineNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionTimelineNode", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionTimelineNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTimelineNode>, &SePlacementNew<SeDefinitionTimelineNode>, &RttiSlRegisterHandler<SeDefinitionTimelineNode>, &RttiOnCreateObjectFromFile<SeDefinitionTimelineNode>);  // 0x00E9E368
SE_RTTI SeInstanceTimelineNode::m_SE_RTTI("SeInstanceTimelineNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceTimelineNode", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceTimelineNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTimelineNode>, &SePlacementNew<SeInstanceTimelineNode>, &RttiSlRegisterHandler<SeInstanceTimelineNode>, &RttiOnCreateObjectFromFile<SeInstanceTimelineNode>);  // 0x00E9BFC0

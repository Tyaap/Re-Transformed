// The SE_RTTI registrations of TrafficManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/TrafficManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"

SE_RTTI TrafficManagerDefinitionNode::m_SE_RTTI("TrafficManagerDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "TrafficManagerDefinitionNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TrafficManagerDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TrafficManagerDefinitionNode>, &SePlacementNew<TrafficManagerDefinitionNode>, &RttiSlRegisterHandler<TrafficManagerDefinitionNode>, &RttiOnCreateObjectFromFile<TrafficManagerDefinitionNode>);  // 0x00EBC948
SE_RTTI TrafficManagerInstanceNode::m_SE_RTTI("TrafficManagerInstanceNode", &SeInstanceNode::m_SE_RTTI, "TrafficManagerInstanceNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TrafficManagerInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TrafficManagerInstanceNode>, &SePlacementNew<TrafficManagerInstanceNode>, &RttiSlRegisterHandler<TrafficManagerInstanceNode>, &RttiOnCreateObjectFromFile<TrafficManagerInstanceNode>);  // 0x00EA7318

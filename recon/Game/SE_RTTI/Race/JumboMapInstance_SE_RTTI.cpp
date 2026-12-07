// The SE_RTTI registrations of JumboMapInstance.cpp.

#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"

#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/RaceNodeManager.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI JumboMapDefinitionNode::m_SE_RTTI("JumboMapDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "JumboMapDefinitionNode", reinterpret_cast<SeManagerBase**>(&RaceNodeManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<JumboMapDefinitionNode>, &SePlacementNew<JumboMapDefinitionNode>, &RttiSlRegisterHandler<JumboMapDefinitionNode>, &RttiOnCreateObjectFromFile<JumboMapDefinitionNode>);  // 0x00EABA58
SE_RTTI JumboMapInstanceNode::m_SE_RTTI("JumboMapInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "JumboMapInstanceNode", reinterpret_cast<SeManagerBase**>(&RaceNodeManager::ms_pSE_RTTI_SINGLETON), 0x240, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<JumboMapInstanceNode>, &SePlacementNew<JumboMapInstanceNode>, &RttiSlRegisterHandler<JumboMapInstanceNode>, &RttiOnCreateObjectFromFile<JumboMapInstanceNode>);  // 0x00E9C220

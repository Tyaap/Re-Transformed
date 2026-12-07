// The SE_RTTI registrations of WaterTrailDefinition.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/WaterTrailDefinition.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"

SE_RTTI WaterTrailDefinitionNode::m_SE_RTTI("WaterTrailDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "WaterTrailDefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), 0x130, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaterTrailDefinitionNode>, &SePlacementNew<WaterTrailDefinitionNode>, &RttiSlRegisterHandler<WaterTrailDefinitionNode>, &RttiOnCreateObjectFromFile<WaterTrailDefinitionNode>);  // 0x00EB0D78

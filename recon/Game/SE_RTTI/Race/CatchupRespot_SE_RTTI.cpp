// The SE_RTTI registrations of CatchupRespot.cpp.

#include "Libraries/Race/Source/CatchupRespot.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"

SE_RTTI CatchupRespotDefinitionNode::m_SE_RTTI("CatchupRespotDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "CatchupRespotDefinitionNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(CatchupRespotDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CatchupRespotDefinitionNode>, &SePlacementNew<CatchupRespotDefinitionNode>, &RttiSlRegisterHandler<CatchupRespotDefinitionNode>, &RttiOnCreateObjectFromFile<CatchupRespotDefinitionNode>);  // 0x00EBE5C8
SE_RTTI CatchupRespotInstanceNode::m_SE_RTTI("CatchupRespotInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "CatchupRespotInstanceNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(CatchupRespotInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CatchupRespotInstanceNode>, &SePlacementNew<CatchupRespotInstanceNode>, &RttiSlRegisterHandler<CatchupRespotInstanceNode>, &RttiOnCreateObjectFromFile<CatchupRespotInstanceNode>);  // 0x00EB67D0
SE_RTTI DistanceRespotDefinitionNode::m_SE_RTTI("DistanceRespotDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "DistanceRespotDefinitionNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(DistanceRespotDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DistanceRespotDefinitionNode>, &SePlacementNew<DistanceRespotDefinitionNode>, &RttiSlRegisterHandler<DistanceRespotDefinitionNode>, &RttiOnCreateObjectFromFile<DistanceRespotDefinitionNode>);  // 0x00E9D528
SE_RTTI DistanceRespotInstanceNode::m_SE_RTTI("DistanceRespotInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "DistanceRespotInstanceNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(DistanceRespotInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DistanceRespotInstanceNode>, &SePlacementNew<DistanceRespotInstanceNode>, &RttiSlRegisterHandler<DistanceRespotInstanceNode>, &RttiOnCreateObjectFromFile<DistanceRespotInstanceNode>);  // 0x00EAC898

// The SE_RTTI registrations of Water13Node.cpp.

#include "Libraries/Water/Common/Water13Node.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI Water13DefNode::m_SE_RTTI("Water13DefNode", &SeDefinitionTransformNode::m_SE_RTTI, "Water13DefNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(Water13DefNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<Water13DefNode>, &SePlacementNew<Water13DefNode>, &RttiSlRegisterHandler<Water13DefNode>, &RttiOnCreateObjectFromFile<Water13DefNode>);  // 0x00EBAA60
SE_RTTI Water13InstanceNode::m_SE_RTTI("Water13InstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "Water13InstanceNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(Water13InstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<Water13InstanceNode>, &SePlacementNew<Water13InstanceNode>, &RttiSlRegisterHandler<Water13InstanceNode>, &RttiOnCreateObjectFromFile<Water13InstanceNode>);  // 0x00E9EF48

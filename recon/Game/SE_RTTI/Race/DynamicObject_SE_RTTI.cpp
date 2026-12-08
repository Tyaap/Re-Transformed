// The SE_RTTI registrations of DynamicObject.cpp.

#include "Libraries/Race/Source/DynamicObject.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/DynamicObjectManager.h"

SE_RTTI DynamicObjectDefinitionNode::m_SE_RTTI("DynamicObjectDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "DynamicObjectDefinitionNode", reinterpret_cast<SeManagerBase**>(&DynamicObjectManager::ms_pSE_RTTI_SINGLETON), sizeof(DynamicObjectDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DynamicObjectDefinitionNode>, &SePlacementNew<DynamicObjectDefinitionNode>, &RttiSlRegisterHandler<DynamicObjectDefinitionNode>, &RttiOnCreateObjectFromFile<DynamicObjectDefinitionNode>);  // 0x00EA4398
SE_RTTI DynamicObjectInstanceNode::m_SE_RTTI("DynamicObjectInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "DynamicObjectInstanceNode", reinterpret_cast<SeManagerBase**>(&DynamicObjectManager::ms_pSE_RTTI_SINGLETON), sizeof(DynamicObjectInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DynamicObjectInstanceNode>, &SePlacementNew<DynamicObjectInstanceNode>, &RttiSlRegisterHandler<DynamicObjectInstanceNode>, &RttiOnCreateObjectFromFile<DynamicObjectInstanceNode>);  // 0x00EB9760

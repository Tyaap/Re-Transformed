// The SE_RTTI registrations of SeCollisionNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionCollisionNode::m_SE_RTTI("SeDefinitionCollisionNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionCollisionNode", reinterpret_cast<SeManagerBase**>(&SePhysicsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionCollisionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionCollisionNode>, &SePlacementNew<SeDefinitionCollisionNode>, &RttiSlRegisterHandler<SeDefinitionCollisionNode>, &RttiOnCreateObjectFromFile<SeDefinitionCollisionNode>);  // 0x00EA8878
SE_RTTI SeInstanceCollisionNode::m_SE_RTTI("SeInstanceCollisionNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceCollisionNode", reinterpret_cast<SeManagerBase**>(&SePhysicsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceCollisionNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceCollisionNode>, &SePlacementNew<SeInstanceCollisionNode>, &RttiSlRegisterHandler<SeInstanceCollisionNode>, &RttiOnCreateObjectFromFile<SeInstanceCollisionNode>);  // 0x00EA9918

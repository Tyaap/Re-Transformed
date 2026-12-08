// The SE_RTTI registrations of SeCollisionMaterialNode.cpp.

#include "SePhysics/Common/SeCollisionMaterialNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePhysics/Common/SePhysicsManager.h"

SE_RTTI SeDefinitionCollisionMaterialNode::m_SE_RTTI("SeDefinitionCollisionMaterialNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionCollisionMaterialNode", reinterpret_cast<SeManagerBase**>(&SePhysicsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionCollisionMaterialNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionCollisionMaterialNode>, &SePlacementNew<SeDefinitionCollisionMaterialNode>, &RttiSlRegisterHandler<SeDefinitionCollisionMaterialNode>, &RttiOnCreateObjectFromFile<SeDefinitionCollisionMaterialNode>);  // 0x00EADDF8

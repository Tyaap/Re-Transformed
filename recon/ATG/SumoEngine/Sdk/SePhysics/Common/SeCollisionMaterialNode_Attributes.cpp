#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCollisionMaterialNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"

void SeDefinitionCollisionMaterialNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00529C10
{
	m_SE_RTTI.m_managerListVisible = 0;
}

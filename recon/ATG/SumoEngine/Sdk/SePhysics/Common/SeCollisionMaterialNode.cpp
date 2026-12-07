#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePhysics/Common/SeCollisionMaterialNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeDefinitionCollisionMaterialNode::SeDefinitionCollisionMaterialNode()
{
	m_unknown80 = 0;
}

SE_RTTI* SeDefinitionCollisionMaterialNode::GetSE_RTTI() const  // 0x00529C40
{
	return &SeDefinitionCollisionMaterialNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionCollisionMaterialNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionCollisionMaterialNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionCollisionMaterialNode::GetManager() const  // 0x00529C50
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionCollisionMaterialNode::GetManagerListVisible()  // 0x00529C70
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionCollisionMaterialNode::GetMetaFileSerialise() const  // 0x00529C80
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionCollisionMaterialNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00529C90
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

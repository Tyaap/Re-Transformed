#include "SeRender/Common/SeEntityShadow.h"
#include "SeEntityShadowManager.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
// An instance made from the definition (with the definition's name and a uid stamp when it has no
// name of its own), filled in and given the definition's data.

class SeMenu;

SeEntityShadowManager* SeEntityShadowManager::ms_pSE_RTTI_SINGLETON;     // 0x00E9A39C

SeEntityShadowManager::SeEntityShadowManager()
{
}

SeDefinitionEntityShadowNode::SeDefinitionEntityShadowNode()
{
}

void SeInstanceEntityShadowNode::OnAddedToGraph()
{
	SeInstanceEntityNode::OnAddedToGraph();
}

// 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2; the class's own override)
void SeInstanceEntityShadowNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceEntityShadowNode::OnCreatedObjectFromFile()
{
	return 1;
}

SE_RTTI* SeEntityShadowManager::GetSE_RTTI() const  // 0x0054BC90
{
	return &SeEntityShadowManager::m_SE_RTTI;
}

SE_RTTI* SeEntityShadowManager::GetSE_RTTIPtr() const
{
	return &SeEntityShadowManager::m_SE_RTTI;
}

SeManagerBase* SeEntityShadowManager::GetManager() const  // 0x0054BCA0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeEntityShadowManager::GetManagerListVisible()  // 0x0054BCC0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeEntityShadowManager::GetMetaFileSerialise() const  // 0x0054BCD0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeEntityShadowManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0054BCE0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionEntityShadowNode::GetSE_RTTI() const  // 0x0054BCF0
{
	return &SeDefinitionEntityShadowNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionEntityShadowNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionEntityShadowNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionEntityShadowNode::GetManager() const  // 0x0054BD00
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionEntityShadowNode::GetManagerListVisible()  // 0x0054BD20
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionEntityShadowNode::GetMetaFileSerialise() const  // 0x0054BD30
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionEntityShadowNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0054BD40
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceEntityShadowNode::GetSE_RTTI() const  // 0x0054BDD0
{
	return &SeInstanceEntityShadowNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceEntityShadowNode::GetSE_RTTIPtr() const
{
	return &SeInstanceEntityShadowNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceEntityShadowNode::GetManager() const  // 0x0054BDE0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceEntityShadowNode::GetManagerListVisible()  // 0x0054BE00
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceEntityShadowNode::GetMetaFileSerialise() const  // 0x0054BE10
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceEntityShadowNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0054BE20
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeInstanceEntityShadowNode::SeInstanceEntityShadowNode()
{
	m_entityFlags.m_shadowCast = 1;
	m_drawMask = 0xBFFFFFFF;
}

SeInstanceEntityShadowNode::~SeInstanceEntityShadowNode()
{
}

SePtr<SeInstanceNode> SeDefinitionEntityShadowNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceEntityShadowNode> instance;
	if (name == 0)
	{
		instance = SeCreateNode<SeInstanceEntityShadowNode>(this, GetName(), m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceEntityShadowNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return instance;
}

void SeDefinitionEntityShadowNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054C230
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszNamePrefix = "SE_ENTITYSHADOW_";
}

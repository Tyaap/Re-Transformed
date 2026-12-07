#include "SeAreaManager.h"
#include "SeRender/Common/SeArea.h"
#include "SeInstanceAreaNode.h"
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

SeAreaManager* SeAreaManager::ms_pSE_RTTI_SINGLETON;         // 0x00E9A394

SeAreaManager::SeAreaManager()
{
}

SeDefinitionAreaNode::SeDefinitionAreaNode()
{
}

SE_RTTI* SeAreaManager::GetSE_RTTI() const  // 0x0053E420
{
	return &SeAreaManager::m_SE_RTTI;
}

SE_RTTI* SeAreaManager::GetSE_RTTIPtr() const
{
	return &SeAreaManager::m_SE_RTTI;
}

SeManagerBase* SeAreaManager::GetManager() const  // 0x0053E430
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAreaManager::GetManagerListVisible()  // 0x0053E450
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAreaManager::GetMetaFileSerialise() const  // 0x0053E460
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAreaManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053E470
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionAreaNode::GetSE_RTTI() const  // 0x0053E480
{
	return &SeDefinitionAreaNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionAreaNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionAreaNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionAreaNode::GetManager() const  // 0x0053E490
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionAreaNode::GetManagerListVisible()  // 0x0053E4B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionAreaNode::GetMetaFileSerialise() const  // 0x0053E4C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionAreaNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0053E4D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceAreaNode::GetSE_RTTI() const  // 0x0053E560
{
	return &SeInstanceAreaNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceAreaNode::GetSE_RTTIPtr() const
{
	return &SeInstanceAreaNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceAreaNode::GetManager() const  // 0x0053E570
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceAreaNode::GetManagerListVisible()  // 0x0053E590
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceAreaNode::GetMetaFileSerialise() const  // 0x0053E5A0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceAreaNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0053E5B0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2; the class's own override)
void SeInstanceAreaNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceAreaNode::OnCreatedObjectFromFile()
{
	return 1;
}

SeInstanceAreaNode::SeInstanceAreaNode()
{
}

SeInstanceAreaNode::~SeInstanceAreaNode()
{
}

SePtr<SeInstanceNode> SeDefinitionAreaNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceAreaNode> instance;
	if (name == 0)
	{
		instance = SeCreateNode<SeInstanceAreaNode>(this, GetName(), m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceAreaNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return instance;
}

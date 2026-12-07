#include "SeSceneGraph/Common/SeLocator.h"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"

#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

SeLocatorManager* SeLocatorManager::ms_pSE_RTTI_SINGLETON;                                                  // 0x00E9A378

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeLocatorManager::SeLocatorManager()
{
}

SeDefinitionLocatorNode::SeDefinitionLocatorNode()
{
}

SeDefinitionLocatorNode::~SeDefinitionLocatorNode()
{
}

SeInstanceLocatorNode::SeInstanceLocatorNode()
{
}

SeInstanceLocatorNode::~SeInstanceLocatorNode()
{
}

int SeInstanceLocatorNode::OnReset()
{
	SeInstanceTransformNode::OnReset();
	return 1;
}

SE_RTTI* SeLocatorManager::GetSE_RTTI() const  // 0x005658C0
{
	return &SeLocatorManager::m_SE_RTTI;
}

SE_RTTI* SeLocatorManager::GetSE_RTTIPtr() const
{
	return &SeLocatorManager::m_SE_RTTI;
}

SeManagerBase* SeLocatorManager::GetManager() const  // 0x005658D0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeLocatorManager::GetManagerListVisible()  // 0x005658F0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeLocatorManager::GetMetaFileSerialise() const  // 0x00565900
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeLocatorManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00565910
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionLocatorNode::GetSE_RTTI() const  // 0x00565920
{
	return &SeDefinitionLocatorNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionLocatorNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionLocatorNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionLocatorNode::GetManager() const  // 0x00565930
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionLocatorNode::GetManagerListVisible()  // 0x00565950
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionLocatorNode::GetMetaFileSerialise() const  // 0x00565960
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionLocatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00565970
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceLocatorNode::GetSE_RTTI() const  // 0x00565980
{
	return &SeInstanceLocatorNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceLocatorNode::GetSE_RTTIPtr() const
{
	return &SeInstanceLocatorNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceLocatorNode::GetManager() const  // 0x00565990
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceLocatorNode::GetManagerListVisible()  // 0x005659C0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceLocatorNode::GetMetaFileSerialise() const  // 0x005659D0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceLocatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005659E0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// An instance made from the definition (with the definition's name and a uid stamp when it has no
// name of its own), filled in and given the definition's data.
SePtr<SeInstanceNode> SeDefinitionLocatorNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceLocatorNode> instance;
	if (name == 0)
	{
		instance = SeCreateNode<SeInstanceLocatorNode>(this, GetName(), m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceLocatorNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return instance;
}

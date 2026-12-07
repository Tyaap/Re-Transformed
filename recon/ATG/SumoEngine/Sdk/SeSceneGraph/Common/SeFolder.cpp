#include "SeDefinitionFolderNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"

#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
// the manager's own folder, named "DefaultFolder" and marked as a system node (0x40000)

SeManagerBase* SeFolderManager::ms_pSE_RTTI_SINGLETON;        // 0x00E9A374

SeDefinitionFolderNode::SeDefinitionFolderNode()
{
}

SeInstanceFolderNode::SeInstanceFolderNode()
{
}

SE_RTTI* SeDefinitionFolderNode::GetSE_RTTI() const  // 0x00568580
{
	return &SeDefinitionFolderNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionFolderNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionFolderNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionFolderNode::GetManager() const  // 0x00568590
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionFolderNode::GetManagerListVisible()  // 0x005685B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionFolderNode::GetMetaFileSerialise() const  // 0x005685C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionFolderNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005685D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceFolderNode::GetSE_RTTI() const  // 0x005685E0
{
	return &SeInstanceFolderNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceFolderNode::GetSE_RTTIPtr() const
{
	return &SeInstanceFolderNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceFolderNode::GetManager() const  // 0x005685F0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceFolderNode::GetManagerListVisible()  // 0x00568610
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceFolderNode::GetMetaFileSerialise() const  // 0x00568620
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceFolderNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00568630
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeFolderManager::SeFolderManager()
{
}

SE_RTTI* SeFolderManager::GetSE_RTTI() const  // 0x005689D0
{
	return &SeFolderManager::m_SE_RTTI;
}

SE_RTTI* SeFolderManager::GetSE_RTTIPtr() const
{
	return &SeFolderManager::m_SE_RTTI;
}

SeManagerBase* SeFolderManager::GetManager() const  // 0x005689E0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeFolderManager::GetManagerListVisible()  // 0x00568A00
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFolderManager::GetMetaFileSerialise() const  // 0x00568A10
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFolderManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00568A20
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeFolderManager::OnCreateObjects()
{
	SePtr<SeDefinitionFolderNode >& defaultFolder = m_pDefaultFolder;
	defaultFolder = SeCreateNode<SeDefinitionFolderNode>();
	defaultFolder->SetUidName("DefaultFolder", 1);
	SeNodeBase* const folder = defaultFolder.Get();
	folder->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	return 1;
}

// its default folder is let go
SeFolderManager::~SeFolderManager()
{
}

// A folder made from the definition, under the given name or its own (with its timestamp).
SePtr<SeInstanceNode> SeDefinitionFolderNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceFolderNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceFolderNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59; the class's own override)
int SeFolderManager::OnOpen()
{
	return 1;
}

// 0x00654060 folded into ScreenSplashManager::DeleteSplashObject on PC (vtable slot 62; the class's own override)
void SeFolderManager::OnDeleteObjects()
{
	m_pDefaultFolder = static_cast<SeDefinitionFolderNode*>(0);
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63; the class's own override)
void SeFolderManager::OnClose()
{
}

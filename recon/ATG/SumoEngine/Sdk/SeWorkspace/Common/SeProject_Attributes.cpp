#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeProject.h"
#include "SeWorkspace/Common/SeProject_Attributes.h"
#include "SeProjectManager.h"

class SeMenu;

SeManagerBase* SeProjectEnd::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeProjectEnd::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeProjectEnd::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeProjectEnd::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// a loaded project becomes the owner project of the nodes that follow
int SeProject::OnCreatedObjectFromFile()
{
	SeNodeBase::SetOwnerProject(this);
	return 1;
}

// The end marker of a loaded project clears the owner project of new nodes.
int SeProjectEnd::OnCreatedObjectFromFile()
{
	SeNodeBase::SetOwnerProject(0);
	return 1;
}

void SeProjectManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0057A910
{
	m_SE_RTTI.m_pszCategory = "File";
}

SE_RTTI* SeProjectEnd::GetSE_RTTI() const
{
	return &SeProjectEnd::m_SE_RTTI;
}

SE_RTTI* SeProjectEnd::GetSE_RTTIPtr() const
{
	return &SeProjectEnd::m_SE_RTTI;
}

// 0x0069E110 folded on PC with ASNDefinitionScreenFadeNode::OnDelete
void SeProject::OnDelete()
{
	this->::SeDefinitionNode::OnDelete();
}

void SeProjectEnd::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
}

void SeProject::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_isUserCreatable = 0;
	m_SE_RTTI.m_isSerialised = 0;
	m_SE_RTTI.m_nodeNameIsAFilename = 1;
	attributes->AddChild("Master_Project", SeDataType(773, 0, 0x7FFFFFFF), &m_masterProject, 1, -1, -1, 0);
	attributes->AddChild("Dirty", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_projectFlags, 1, 0, -1, 0);
	attributes->AddChild("Saveable", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_projectFlags, 1, 1, -1, 0);
	attributes->AddChild("Edit state", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_projectFlags, 4, 2, -1, 0);
}

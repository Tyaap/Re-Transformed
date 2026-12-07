#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeWorkspace/Common/SeWorkspace_Attributes.h"
#include "SeWorkspace.h"
#include "SeWorkspaceManager.h"

// The class's SE_RTTI object is declared here and not defined. SeWorkspaceEnd::m_SE_RTTI, the kRtti_* names and RttiField are
// guesses (same convention as the other reconstructed engine classes).

class SeMenu;

SeManagerBase* SeWorkspaceEnd::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeWorkspaceEnd::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeWorkspaceEnd::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeWorkspaceEnd::SetMetaFileSerialise(unsigned int value)
{
	m_SE_RTTI.m_metaFileSerialise = value;
}

// a loaded workspace becomes the owner workspace of the nodes that follow
int SeWorkspace::OnCreatedObjectFromFile()
{
	SeNodeBase::SetOwnerWorkspace(this);
	return 1;
}

// a workspace end marker loaded from a file belongs to no workspace
int SeWorkspaceEnd::OnCreatedObjectFromFile()
{
	SetOwnerWorkspace(0);
	return 1;
}

void SeWorkspaceManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x005791A0
{
	m_SE_RTTI.m_pszCategory = "File";
}

void SeWorkspace::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_nodeNameIsAFilename = 1;
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_isUserCreatable = 0;
	m_SE_RTTI.m_isSerialised = 0;
}

// registers no attributes; only hides this class from the manager list
void SeWorkspaceEnd::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
}

SE_RTTI* SeWorkspaceEnd::GetSE_RTTI() const
{
	return &SeWorkspaceEnd::m_SE_RTTI;
}

SE_RTTI* SeWorkspaceEnd::GetSE_RTTIPtr() const
{
	return &SeWorkspaceEnd::m_SE_RTTI;
}

#include "SeManagedNode.h"
#include "SeManagerBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeNodeBase.h"
#include "SlCore/Common/SlDebug.h"

class SeMenu;

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeManagedNode::SeManagedNode()
{
}

// The managed node's destructor has nothing of its own; the node's destructor follows.
SeManagedNode::~SeManagedNode()
{
}

SE_RTTI* SeManagedNode::GetSE_RTTI() const  // 0x0050F840
{
	return &SeManagedNode::m_SE_RTTI;
}

SE_RTTI* SeManagedNode::GetSE_RTTIPtr() const
{
	return &SeManagedNode::m_SE_RTTI;
}

SeManagerBase* SeManagedNode::GetManager() const  // 0x0050F850
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeManagedNode::GetManagerListVisible()  // 0x0050F870
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeManagedNode::GetMetaFileSerialise() const  // 0x0050F880
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeManagedNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0050F890
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeManagedNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeManagedNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// RegisterNode: a node not yet resolved waits on the resolve list; the node is registered with its
// manager unless it has none or is a template (flag 0x80000000).
int SeManagedNode::RegisterNode()
{
	if (OnPostLoadResolve() == 0)
	{
		SeNodeBase::AddToResolveList(this);
	}
	if (GetManager() != 0 && (m_nodeFlags & SeNodeBaseFlag_Registered) == 0)
	{
		return GetManager()->RegisterManagedNode(this);
	}
	const char* name = GetName();
	SlDebugPrintfNoLevel("SeManagedNode::RegisterNode Node: %s (%s) has no registered manager.\n", name, GetClassName());
	return 0;
}

// UnRegisterNode: a template node (flag 0x80000000) with a manager is taken off its manager's lists; any
// other node reports that it has no manager.
int SeManagedNode::UnRegisterNode()
{
	if (GetManager() != 0 && (m_nodeFlags & SeNodeBaseFlag_Registered) != 0)
	{
		return GetManager()->UnRegisterManagedNode(this);
	}
	const char* name = GetName();
	SlDebugPrintfNoLevel("SeManagedNode::UnRegisterNode Node: %s (%s) has no registered manager.\n", name, GetClassName());
	return 0;
}

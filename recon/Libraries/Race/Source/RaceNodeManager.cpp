// Note on the destructor: it stores the vtable and calls the non-deleting SeManagerBase
// destructor (requested name: SeManagerBase::~SeManagerBase). The
// generated SeManagerBase header cannot declare that destructor yet, so the compiled check
// output calls the root class destructor instead. The source here is the same either way.
// Identifiers that are not from the matched symbols are
// descriptive guesses: the kRtti_* offsets and the RttiField helper.
#include "RaceNodeManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

// The class's SE_RTTI object (RaceNodeManager::m_SE_RTTI, sizeof 0x25C):
// every global this file touches lies inside it.

RaceNodeManager::RaceNodeManager()
{
	SetUidName("RaceNodeManager", 1);
}

SE_RTTI* RaceNodeManager::GetSE_RTTI() const
{
	return &RaceNodeManager::m_SE_RTTI;
}

SE_RTTI* RaceNodeManager::GetSE_RTTIPtr() const
{
	return &RaceNodeManager::m_SE_RTTI;
}

int RaceNodeManager::GetManagerListVisible()
{
	return RaceNodeManager::m_SE_RTTI.m_managerListVisible;
}

unsigned int RaceNodeManager::GetMetaFileSerialise() const
{
	return RaceNodeManager::m_SE_RTTI.m_metaFileSerialise;
}

void RaceNodeManager::SetMetaFileSerialise(unsigned int serialise)
{
	RaceNodeManager::m_SE_RTTI.m_metaFileSerialise = serialise;
}

void RaceNodeManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	RaceNodeManager::m_SE_RTTI.m_pszIcon = "Icons/EmActorNode.bmp";
	RaceNodeManager::m_SE_RTTI.m_pszOpenIcon = "Icons/EmActorNode.bmp";
	RaceNodeManager::m_SE_RTTI.m_pszCategory = "RaceNodes";
}

SeManagerBase* RaceNodeManager::GetManager() const
{
	SeManagerBase** const managerPtr = RaceNodeManager::m_SE_RTTI.m_ppManager;
	if (managerPtr != 0 && *managerPtr != 0)
	{
		return *managerPtr;
	}
	return 0;
}

RaceNodeManager::~RaceNodeManager()
{
}

SeManagerBase* RaceNodeManager::ms_pSE_RTTI_SINGLETON;                                       // 0x00E9A43C (RaceNodeManager; also the JumboMap nodes' manager)

// Every instance not flagged 0x4000 gets its post update, under the instance lock.
void RaceNodeManager::OnPostUpdate()
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	SeManagedNodeMap::const_iterator node = m_pInstances->begin();
	while (node != m_pInstances->end())
	{
		SeNodeBase* const instance = node->second;
		if ((instance->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			instance->OnPostUpdate();
		}
		++node;
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

int RaceNodeManager::OnOpen()
{
	return 1;
}

void RaceNodeManager::Close()
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void RaceNodeManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int RaceNodeManager::OnReset()
{
	return this->::SeManagerBase::OnReset();
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int RaceNodeManager::OnDump()
{
	return this->::SeManagerBase::OnDump();
}

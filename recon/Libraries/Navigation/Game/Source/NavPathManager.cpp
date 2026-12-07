// Identifiers that are not from the matched symbols are
// descriptive guesses: NavPathManager_PlacementCreate, NavPathManager::m_SE_RTTI, the kRtti_* offsets
// and what they are said to mean, RttiField, memory.
#include "NavPathManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"

class SeMenu;

// zero-initialised data of this file (formerly mirrored from the executable)
SeManagerBase* NavPathManager::ms_pSE_RTTI_SINGLETON;                 // 0x00E9A428

// 0x004119E0: constructs a NavPathManager in caller-supplied memory.
SeManagerBase* NavPathManager::GetManager() const
{
	// the RTTI holds a pointer to the slot that holds the manager instance
	SeManagerBase** const ppManager = m_SE_RTTI.m_ppManager;
	if (ppManager != 0 && *ppManager != 0)
	{
		return *ppManager;
	}
	return 0;
}

int NavPathManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int NavPathManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void NavPathManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void NavPathManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszCategory = "NavPath";
}

NavPathManager::~NavPathManager()
{
}

SE_RTTI* NavPathManager::GetSE_RTTI() const
{
	return &NavPathManager::m_SE_RTTI;
}

SE_RTTI* NavPathManager::GetSE_RTTIPtr() const
{
	return &NavPathManager::m_SE_RTTI;
}

void NavPathManager::Close()
{
}

// 0x0044A790 folded on PC with RaceNodeManager::OnPostUpdate
void NavPathManager::OnPostUpdate()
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

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void NavPathManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int NavPathManager::OnReset()
{
	return this->::SeManagerBase::OnReset();
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int NavPathManager::OnDump()
{
	return this->::SeManagerBase::OnDump();
}

// 0x0067F970 folded on PC with DriftZoneMarkerManager::OnOpen
int NavPathManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 2);
	return 1;
}

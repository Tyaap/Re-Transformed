// Not reconstructed here, on purpose:
// * GetSE_RTTIPtr() const - is declared `void` in the generated
// header, so a body returning the RTTI address cannot be written against it.
// * OnReset, OnDump - inside this file's range, but there is no pseudo-C for them in decomp/.
// * OnOpen - attributed to another source file.
// Identifiers that are not from the matched symbols are descriptive guesses:
// DriftZoneMarkerManager::m_SE_RTTI, the kRtti_* constants and their meanings, RttiField, managerHandle.
#include "DriftZoneMarkerManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagedNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"

class SeMenu;

DriftZoneMarkerManager* DriftZoneMarkerManager::ms_pSE_RTTI_SINGLETON;          // 0x00E9A3E0

// The class's SE_RTTI block (0x25C bytes).
// In the original it is presumably a static member created by the engine's RTTI macro; the generated
// header has no such member, so it is only declared here. Its initialiser is not part of this file's
// pseudo-C.

DriftZoneMarkerManager::DriftZoneMarkerManager()
{
	SetUidName("DriftZoneMarkerManager", 1);
}

SE_RTTI* DriftZoneMarkerManager::GetSE_RTTI() const
{
	return &DriftZoneMarkerManager::m_SE_RTTI;
}

SE_RTTI* DriftZoneMarkerManager::GetSE_RTTIPtr() const
{
	return &DriftZoneMarkerManager::m_SE_RTTI;
}

int DriftZoneMarkerManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DriftZoneMarkerManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DriftZoneMarkerManager::SetMetaFileSerialise(unsigned int value)
{
	m_SE_RTTI.m_metaFileSerialise = value;
}

void DriftZoneMarkerManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "DriftZoneMarker";
}

// SE_RTTI::m_ppManager points at a slot holding the manager for this class; the result is
// a manager pointer.
SeManagerBase* DriftZoneMarkerManager::GetManager() const
{
	SeManagerBase* const* const managerHandle = m_SE_RTTI.m_ppManager;
	if (managerHandle != 0 && *managerHandle != 0)
	{
		return *managerHandle;
	}
	return 0;
}

// The destructor calls SeManagerBase::~SeManagerBase and, in the deleting form, frees through
// GetGlobalAllocator().
DriftZoneMarkerManager::~DriftZoneMarkerManager()
{
}

// the frame callbacks 1 and 2 (folded: SeTrailManager shares this body)
int DriftZoneMarkerManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 2);
	return 1;
}

void DriftZoneMarkerManager::Close()
{
}

// 0x0044A790 folded on PC with RaceNodeManager::OnPostUpdate
void DriftZoneMarkerManager::OnPostUpdate()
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
void DriftZoneMarkerManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int DriftZoneMarkerManager::OnReset()
{
	return this->::SeManagerBase::OnReset();
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int DriftZoneMarkerManager::OnDump()
{
	return this->::SeManagerBase::OnDump();
}

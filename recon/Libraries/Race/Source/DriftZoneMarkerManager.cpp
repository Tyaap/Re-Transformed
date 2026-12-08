#include "DriftZoneMarkerManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"

class SeMenu;

DriftZoneMarkerManager* DriftZoneMarkerManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E0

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

DriftZoneMarkerManager::~DriftZoneMarkerManager()
{
}

// the frame callbacks 1 and 2
int DriftZoneMarkerManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	return 1;
}

void DriftZoneMarkerManager::Close()
{
}

// 0x0044A790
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

// 0x0050CA90
void DriftZoneMarkerManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

// 0x0066F540
int DriftZoneMarkerManager::OnReset()
{
	return SeManagerBase::OnReset();
}

// 0x0066F550
int DriftZoneMarkerManager::OnDump()
{
	return SeManagerBase::OnDump();
}

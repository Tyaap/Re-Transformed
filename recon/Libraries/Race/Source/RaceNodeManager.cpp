#include "RaceNodeManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "VehicleAudioTweaks.h"

class SeMenu;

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

SeManagerBase* RaceNodeManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A43C (RaceNodeManager; also the JumboMap nodes' manager)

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

void RaceNodeManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

int RaceNodeManager::OnReset()
{
	return SeManagerBase::OnReset();
}

int RaceNodeManager::OnDump()
{
	return SeManagerBase::OnDump();
}

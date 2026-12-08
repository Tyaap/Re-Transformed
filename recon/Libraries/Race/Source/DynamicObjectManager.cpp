#include "DynamicObject.h"
#include "DynamicObjectManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"

class SeMenu;

namespace
{
	// Second argument of SeApp::AddCallback: selects the post-update callback.
	const int kSeAppCallback_PostUpdate = 2;
}

DynamicObjectManager* DynamicObjectManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E8

DynamicObjectManager::DynamicObjectManager()
{
	SetUidName("DynamicObjectManager", 1);
	m_enabled = 0;
}

SE_RTTI* DynamicObjectManager::GetSE_RTTI() const
{
	return &DynamicObjectManager::m_SE_RTTI;
}

SE_RTTI* DynamicObjectManager::GetSE_RTTIPtr() const
{
	return &DynamicObjectManager::m_SE_RTTI;
}

int DynamicObjectManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DynamicObjectManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DynamicObjectManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void DynamicObjectManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszCategory = "DynamicObject";
}

void DynamicObjectManager::Enable(unsigned int enable)
{
	m_enabled = enable;
}

SeManagerBase* DynamicObjectManager::GetManager() const
{
	SeManagerBase* const* const managerHandle =
		m_SE_RTTI.m_ppManager;
	if (managerHandle != 0 && *managerHandle != 0)
	{
		return *managerHandle;
	}
	return 0;
}

DynamicObjectManager::~DynamicObjectManager()
{
}

int DynamicObjectManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, kSeAppCallback_PostUpdate);
	return 1;
}

// While enabled, calls OnPostUpdate on every registered instance without SeNodeBaseFlag_ReadyForDeletion set,
// holding the manager's instance lock.
void DynamicObjectManager::OnPostUpdate()
{
	if (m_enabled != 0)
	{
		m_instanceLock.Lock();
		++m_instanceWalks;
		for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
		{
			SeManagedNode* const instance = node->second;
			if ((instance->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
			{
				instance->OnPostUpdate();
			}
		}
		--m_instanceWalks;
		m_instanceLock.Unlock();
	}
}

void DynamicObjectManager::Close()
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void DynamicObjectManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

// 0x0066F540 folded on PC with CameoObjectManager::OnReset
int DynamicObjectManager::OnReset()
{
	return SeManagerBase::OnReset();
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int DynamicObjectManager::OnDump()
{
	return SeManagerBase::OnDump();
}

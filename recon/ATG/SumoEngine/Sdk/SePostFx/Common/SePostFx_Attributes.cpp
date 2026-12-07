#include "SeCore/Common/SeApp.h"
#include "SePostFxManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

class SeMenu;

SePostFxManager* SePostFxManager::ms_pSE_RTTI_SINGLETON; // 0x00E9A42C

SE_RTTI* SePostFxManager::GetSE_RTTI() const  // 0x005361B0
{
	return &SePostFxManager::m_SE_RTTI;
}

SE_RTTI* SePostFxManager::GetSE_RTTIPtr() const
{
	return &SePostFxManager::m_SE_RTTI;
}

SeManagerBase* SePostFxManager::GetManager() const  // 0x005361C0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SePostFxManager::GetManagerListVisible()  // 0x005361E0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SePostFxManager::GetMetaFileSerialise() const  // 0x005361F0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SePostFxManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00536200
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SePostFxManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00536EA0
{
	m_SE_RTTI.m_pszCategory = "Sfx";
}

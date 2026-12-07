// Note on the destructor: it destroys the SumoAvatarManager_Platform member object (the class has a single base, SeManagerBase,
// so it is not a second base) and calls SeManagerBase::~SeManagerBase. Nothing else happens, so the source body is empty.
// GetSE_RTTI / GetSE_RTTIPtr and OnRegisterAttributes are not defined here (the latter belongs to
// SumoAvatarManager_Attributes.cpp).
// Identifiers that are not from the matched symbols are descriptive guesses: SumoAvatarManager::m_SE_RTTI (the SE_RTTI
// object; most likely a static member of the class in the original), m_platform (the member), the kRtti_* offsets and
// the RttiField helper.
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"
#include "Libraries/SumoAvatar/PcDx9/SumoAvatarManager_Platform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"

SumoAvatarManager* SumoAvatarManager::ms_pSE_RTTI_SINGLETON;    // 0x00E9A440

SeManagerBase* SumoAvatarManager::GetManager() const
{
	SeManagerBase** const managerPtr = m_SE_RTTI.m_ppManager;
	if (managerPtr != 0 && *managerPtr != 0)
	{
		return *managerPtr;
	}
	return 0;
}

int SumoAvatarManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SumoAvatarManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SumoAvatarManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SumoAvatarManager::~SumoAvatarManager()
{
}

int SumoAvatarManager::OnOpen()
{
	return 1;
}

void SumoAvatarManager::OnClose()
{
}

void SumoAvatarManager::OnDeleteObjects()
{
}

void SumoAvatarManager::InitialiseAvatars()
{
}

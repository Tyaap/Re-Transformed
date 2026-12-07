// Registers no attributes; the managers are hidden from the editor (Wii U 0227B8D4 stores to
// SeManagerBase::m_SE_RTTI too).
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"

class SeMenu;

void SumoAvatarManager::OnRegisterAttributes(SeAttribute* attribute, SeMenu* menu)
{
	SeManagerBase::m_SE_RTTI.m_classShowInEditor = 0;
}

SE_RTTI* SumoAvatarManager::GetSE_RTTI() const
{
	return &SumoAvatarManager::m_SE_RTTI;
}

SE_RTTI* SumoAvatarManager::GetSE_RTTIPtr() const
{
	return &SumoAvatarManager::m_SE_RTTI;
}

// 0x0045FC10 folded into Race_GameTypeBase::DisablePositionLaps on PC (identical code)
int SumoAvatarManager::HasAvatars() const
{
	return 0;
}

// SumoPlatform_Platform.cpp: split from SumoPlatformSupport.cpp (the Wii U object SumoPlatform_Platform holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/AchievementSystemPlatform.h"
#include "steam_api.h"
#include "SlCore/Common/SlDebug.h"

// (the object in ESI) the words cleared and the overlay callback registered
SumoPlatform_Platform::SumoPlatform_Platform()
	: m_online(0), m_signInUI(0), m_signingIn(0), m_signInResult(0), m_unknown10(0), m_threadParam(0),
	m_overlayCallback(this, &SumoPlatform_Platform::OnGameOverlayActivated), m_steamInitialised(0), m_overlayActive(0)
{
}

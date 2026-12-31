#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "cButtonBar.h"
#include "cFriendsMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLicence.h"
#include "cOptionsCredits.h"
#include "cPartyMenu.h"
#include "cPartyPlayChooseNetType.h"
#include "cUnlockPopupHelper.h"
#include "SlInput/Common/SlInputDevices.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kMaxPads = 4;
}

bool cPartyMenu::m_Disabled;  // 0x00C52918  cPartyMenu::m_Disabled
bool cPartyMenu::m_bCheckPartyMinigamePlayers;  // 0x00C52919
bool cPartyMenu::m_bDoingPartyMinigamePopup;  // 0x00C5291A
bool cPartyMenu::m_bQuitPartyMenu;  // 0x00C5291B

bool cPartyMenu::m_bDoingPadChangedPopup;  // 0x00C5291C  cleared by the constructor
bool g_cPartyMenu_FriendsPromptFlash;  // 0x00C526CA
bool g_cPartyMenu_Blocked;  // 0x00C526C8

cPartyMenu::cPartyMenu()
{
	m_signingIn = 0;
	m_noFriendsButton = 0;
	m_unknown1D = 0;
	cPartyMenu::m_bDoingPartyMinigamePopup = false;
	cPartyMenu::m_bDoingPadChangedPopup = false;
	m_padMask = 0;
}

void cPartyMenu::PreUpdate()
{
	NextState();
}

void cPartyMenu::PostUpdate()
{
	NextState();
}

// the pads present; the button bar's party members are redrawn when that changes
void cPartyMenu::UpdateControllerChanges()
{
	unsigned int mask = 0;
	const SlInputDeviceVector& devices = *SlInput::m_Gamepad;
	for (unsigned int pad = 0; pad < kMaxPads; ++pad)
	{
		if (pad <SlInput::GetNumInputDevices())
		{
			const unsigned int listed = static_cast<unsigned int>(devices.size());
			if (listed != 0 && pad < listed)
			{
				const SlInputDevice* const device = devices[pad];
				if (device != 0 && static_cast<int>(device->m_present) != 0)
				{
					mask |= (1 << pad);
				}
			}
		}
	}
	if (mask != m_padMask)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->UpdatePartyMemberGfx(true);
		m_padMask = mask;
	}
}

// the friends button (the friends overlay, once signed in and allowed), and each pad's party
// button: joining (the announcer counts the party) or leaving (not the master pad)
void cPartyMenu::Update()
{
	if (cOptionsCredits::m_bPlaying || static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen) == 0)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetFriendsPromptFlash(g_cPartyMenu_FriendsPromptFlash);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->UpdateFriendsListFlash();
	UpdateControllerChanges();
	if (m_bDoingPadChangedPopup || cUnlockPopupHelper::m_bTriggeredUnlockPopup || cLicence::m_bTriggeredLicence || cFriendsMenu::m_bTriggeredFriends ||
		g_cPartyMenu_Blocked || m_Disabled)
	{
		return;
	}
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	if (m_signingIn != 0 && platform->m_pPlatform->m_signingIn == 0)
	{
		SumoPlatform::GetInstance();
		m_signingIn = 0;
	}
	if (platform->m_pPlatform->m_signingIn == 1)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (!m_bCheckPartyMinigamePlayers)
	{
		if ((buttons & cFrontEndManager::Button_X) != 0 && m_noFriendsButton == 0 && !cLicence::m_bTriggeredLicence)
		{
			SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
			const int status = user->GetStatus();
			const int online = user->IsOnline();
			if (status == 3 || status == 2 || online != 0)
			{
				if (!PartyManager::IsNetworkAvailableForMaster(false))
				{
					m_signingIn = 1;
					PartyManager::SignInFlow(PartyManager::kFlow_Platform, false, 0);
				}
				else if (user->IsAllowedToViewFriendsProfiles() != 0 && user->IsAllowedCommunicationWithFriends() != 0)
				{
					Network_ShowFriendsUI();
				}
				else
				{
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_PARENTAL_RESTRICTED"), 0, 0, -1, 0, 0, -1, 0);
				}
			}
			else
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NOTGOLDENABLED"), 0, 0, -1, 0, 0, -1, 0);
			}
		}
	}
	else if (m_bDoingPartyMinigamePopup)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(3, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	}

	// not in the original: a test run's menu presses may come from any of the four pads ("2S"), with no device behind them
	const unsigned int pads = SartTestHooks::AutoMenu() != 0 ? 4 : SlInput::GetNumInputDevices();
	if (pads == 0)
	{
		return;
	}
	unsigned int pad = 0;
	do
	{
		if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(pad) & cFrontEndManager::Button_Start) != 0)
		{
			const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
			if (mode == eFrontEndMode_TimeAttack || mode == eFrontEndMode_Online || (mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal))
			{
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Error, OutputRouting_Main);
				return;
			}
			if (!PartyManager::IsMemberEnabled(pad))
			{
				PartyManager::EnableMember(pad);
				switch (PartyManager::CountMemberNum())
				{
				case 2:
					Announcer::PlayAnnouncerShout(HASH_P2Joined, 0, 0, 2000);
					break;
				case 3:
					Announcer::PlayAnnouncerShout(HASH_P3Joined, 0, 0, 2000);
					break;
				case 4:
					Announcer::PlayAnnouncerShout(HASH_P4Joined, 0, 0, 2000);
					break;
				case 5:
					Announcer::PlayAnnouncerShout(HASH_P5Joined, 0, 0, 2000);
					break;
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->UpdatePartyMemberGfx(false);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			}
			else if (pad != cFrontEndManager::m_MasterPlayerDevice)
			{
				if (mode == eFrontEndMode_PartyPlay && PartyManager::CountMemberNum() < 3)
				{
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Error, OutputRouting_Main);
					return;
				}
				PartyManager::DisableMember(pad);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->UpdatePartyMemberGfx(false);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			}
		}
		++pad;
	} while (pad < pads);
}

void cPartyMenu::Finish()
{
}

cPartyMenu::~cPartyMenu()
{
}

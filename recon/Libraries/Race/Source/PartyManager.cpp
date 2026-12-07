#include "Libraries/Race/Source/PartyManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SumoUserEvent.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GameDatabase.h"

// The local "party": which of the four pads have joined and what each has picked. All of it is
// static data: "active", the master member's pad, one "enabled" byte per pad and a 0x2C byte
// record per pad (name, pad type, character, offline party play score).
//
// The data and GetEnabledMemberData are static members of the original; the record type name is guessed.

struct PartyManager::MemberData
{
	char m_name[0x20];
	int m_padType;
	int m_character;
	int m_offlineScore;
};

bool PartyManager::ms_bInitialised;                                          // 0x00BD0F38
int PartyManager::ms_masterMember;                                           // 0x00BD0F3C
unsigned char PartyManager::ms_padEnabled[4];                                // 0x00BD0F40
PartyManager::MemberData PartyManager::ms_memberData[4];                     // 0x00BD0E88

char PartyManager::DEFAULT_NAME[4][0x20] = { "Player 1", "Player 2", "Player 3", "Player 4" };   // 0x00B72998

void PartyManager_OnUserEvent(SumoUserEvent* event);                      // 0x00703A60

PartyManager::MemberData* PartyManager::GetEnabledMemberData(unsigned int pad)
{
	if (ms_bInitialised && pad < 4 && ms_padEnabled[pad] != 0)
	{
		return &ms_memberData[pad];
	}
	return 0;
}

int PartyManager::SignInErrorReport(int result, void* callback)
{
	switch (result)
	{
	case SumoPlatform::kSignIn_NotEnabled2:
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NOTGOLDENABLED"), reinterpret_cast<void (*)(void*, int)>(callback), 0, -1, 0, 0, -1, 0);
		return kSignIn_Stopped;
	case SumoPlatform::kSignIn_NotEnabled:
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NOTGOLDENABLED"), reinterpret_cast<void (*)(void*, int)>(callback), 0, -1, 0, 0, -1, 0);
		return kSignIn_Stopped;
	case SumoPlatform::kSignIn_NoConnection:
	case SumoPlatform::kSignIn_NoConnection2:
	case SumoPlatform::kSignIn_NoConnection3:
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), reinterpret_cast<void (*)(void*, int)>(callback), 0, -1, 0, 0, -1, 0);
		return kSignIn_Stopped;
	default:
		return kSignIn_Started;
	}
}

unsigned char PartyManager::IsInitialised()
{
	return ms_bInitialised;
}

unsigned char PartyManager::IsMemberEnabled(unsigned int pad)
{
	if (ms_bInitialised && pad < 4)
	{
		return ms_padEnabled[pad];
	}
	return 0;
}

unsigned int PartyManager::CountMemberNum()
{
	unsigned int count = 0;
	if (ms_bInitialised)
	{
		count = ms_padEnabled[0] != 0;
		if (ms_padEnabled[1] != 0)
		{
			++count;
		}
		if (ms_padEnabled[2] != 0)
		{
			++count;
		}
		if (ms_padEnabled[3] != 0)
		{
			++count;
		}
	}
	return count;
}

// the pad of the n-th enabled member
unsigned int PartyManager::GetPadIndexByCount(unsigned int count)
{
	if (ms_bInitialised)
	{
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			if (ms_padEnabled[pad] != 0)
			{
				if (count == 0)
				{
					return pad;
				}
				--count;
			}
		}
	}
	return 0;
}

int PartyManager::GetMasterMember()
{
	return ms_masterMember;
}

// The pads of the members that are signed in online (bit per pad; 0 while inactive), and whether
// every member is signed in at all (status not 0). Both have the platform's GetInstance inlined.

unsigned char PartyManager::GetOnlinePadMask()
{
	unsigned char mask = 0;
	if (ms_bInitialised)
	{
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			if (ms_padEnabled[pad] != 0)
			{
				SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetUser(pad);
				if (user != 0 && user->IsOnline() != 0)
				{
					mask |= static_cast<unsigned char>(1 << pad);
				}
			}
		}
	}
	return mask;
}

unsigned char PartyManager::GetPadMask()
{
	unsigned char mask = 0;
	if (ms_bInitialised)
	{
		if (ms_padEnabled[0] != 0)
		{
			mask = 1;
		}
		if (ms_padEnabled[1] != 0)
		{
			mask |= 2;
		}
		if (ms_padEnabled[2] != 0)
		{
			mask |= 4;
		}
		if (ms_padEnabled[3] != 0)
		{
			mask |= 8;
		}
	}
	return mask;
}

int PartyManager::GetMemberPadType(unsigned int pad)
{
	const MemberData* const member = GetEnabledMemberData(pad);
	return member != 0 ? member->m_padType : 0;
}

int PartyManager::GetMemberCharacter(unsigned int pad)
{
	const MemberData* const member = GetEnabledMemberData(pad);
	return member != 0 ? member->m_character : -1;
}

void PartyManager::SetMemberCharacter(unsigned int pad, int character)
{
	MemberData* const member = GetEnabledMemberData(pad);
	if (member != 0)
	{
		member->m_character = character;
	}
}

int PartyManager::GetMemberPartyPlayOfflineScore(unsigned int pad)
{
	const MemberData* const member = GetEnabledMemberData(pad);
	return member != 0 ? member->m_offlineScore : 0;
}

void PartyManager::SetMemberPartyPlayOfflineScore(unsigned int pad, unsigned int score)
{
	MemberData* const member = GetEnabledMemberData(pad);
	if (member != 0)
	{
		member->m_offlineScore = static_cast<int>(score);
	}
}

void PartyManager::IncrementMemberPartyPlayOfflineScore(unsigned int pad, unsigned int score)
{
	MemberData* const member = GetEnabledMemberData(pad);
	if (member != 0)
	{
		member->m_offlineScore += static_cast<int>(score);
	}
}

bool PartyManager::IsEveryoneSignedIn()
{
	if (ms_bInitialised)
	{
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			if (ms_padEnabled[pad] != 0)
			{
				SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetUser(pad);
				if (user->GetStatus() == SumoUser::kStatus_NotSignedIn)
				{
					return 0;
				}
			}
		}
	}
	return 1;
}

bool PartyManager::IsNetworkAvailableForUser(bool platformCheck, SumoUser* user)
{
	if (user == 0)
	{
		return false;
	}
	if (platformCheck)
	{
		return SumoPlatform::GetInstance()->m_pPlatform->m_signInUI != 0 && user->GetStatus() != SumoUser::kStatus_NotSignedIn;
	}
	const int online = user->IsOnline();
	const bool guest = user->m_pImpl->m_guest != 0;
	return user->IsAllowedOnlinePlay() != 0 && (guest || online == 1);
}

// LoadMemberStrings: the four default player names ("PLAYER_1" .. "PLAYER_4" of the button bar's
// text, 0x20 bytes each).
void PartyManager::LoadMemberStrings()
{
	char* target = DEFAULT_NAME[0];
	unsigned int player = 0;
	do
	{
		++player;
		char name[32];
		sprintf_s(name, 0x20, "PLAYER_%d", player);
		const unsigned int text = Hash(name);
		const unsigned int bar = Hash("BUTTON_BAR");
		const char* const source = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(bar, text);
		if (source != 0)
		{
			strcpy_s(target, 0x20, source);
		}
		target += 0x20;
	} while (player < 4);
}

int FrontEnd_PassThrough(int value)
{
	return value;
}

void PartyManager::Reset()
{
	ms_bInitialised = false;
	ms_masterMember = 0;
	ms_padEnabled[0] = 0;
	ms_padEnabled[1] = 0;
	ms_padEnabled[2] = 0;
	ms_padEnabled[3] = 0;
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		ms_memberData[pad].m_name[0] = 0;
		ms_memberData[pad].m_padType = 0;
	}
}

bool PartyManager::IsNetworkAvailableForAll(bool platformCheck)
{
	if (ms_bInitialised)
	{
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			if (ms_padEnabled[pad] != 0 &&
				!IsNetworkAvailableForUser(platformCheck, SumoPlatform::GetInstance()->m_userManager.GetUser(pad)))
			{
				return 0;
			}
		}
	}
	return 1;
}

bool PartyManager::IsNetworkAvailableForMaster(bool platformCheck)
{
	return IsNetworkAvailableForUser(platformCheck, SumoPlatform::GetInstance()->m_userManager.GetMasterUser());
}

bool PartyManager::RemoveMember(unsigned int pad)
{
	if (!ms_bInitialised || pad >= 4 || ms_padEnabled[pad] == 0)
	{
		return 0;
	}
	if (static_cast<SlGamepad*>(g_InputDevicesByPad[pad]) != 0)
	{
		static_cast<SlGamepad*>(g_InputDevicesByPad[pad])->m_inUse = 0;
	}
	ms_padEnabled[pad] = 0;
	ms_memberData[pad].m_name[0] = 0;
	ms_memberData[pad].m_padType = 0;
	return 1;
}

// The name a member shows: the platform's name of a signed-in user, else their online name, else
// the default for the pad. Everyone but the master gets their pad number after it, in the 0x10
// characters that leaves.
void PartyManager::UpdateMemberName(unsigned int pad)
{
	SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetUser(pad);
	const char* const defaultName = DEFAULT_NAME[pad];
	SlStringT<char> name(defaultName);
	if (user != 0 && user->GetStatus() != SumoUser::kStatus_NotSignedIn && user->GetStatus() != SumoUser::kStatus_ConnectionLost)
	{
		if (user->IsOnline() == 0)
		{
			user->GetOnlineName(name);
		}
		else
		{
			user->GetPlatformName(name);
			if (name.m_pData == 0 || *name.m_pData == 0)
			{
				user->GetOnlineName(name);
			}
		}
	}
	if (name.m_pData == 0 || *name.m_pData == 0)
	{
		name = defaultName;
	}
	unsigned int length = name.m_uLength;
	const char* const text = length != 0 ? name.m_pData : g_pEmptyString;
	if (length >= 0x1F)
	{
		length = 0x1F;
	}
	char* const out = ms_memberData[pad].m_name;
	strncpy_s(out, 0x20, text, length);
	char suffix[5] = { 0 };
	unsigned int suffixLength = 0;
	if (pad != static_cast<unsigned int>(ms_masterMember))
	{
		suffixLength = sprintf_s(suffix, 5, "(%d)", pad + 1);
	}
	if (0xF - suffixLength < length)
	{
		length = 0x10 - suffixLength;
	}
	strncpy_s(out + length, 5, suffix, suffixLength);
	out[suffixLength + length] = 0;
}

char* PartyManager::GetMemberName(unsigned int pad)
{
	UpdateMemberName(pad);
	MemberData* const member = GetEnabledMemberData(pad);
	return member != 0 ? member->m_name : const_cast<char*>("");
}

// The member's pad type: the gamepad's type in the high bits, its sub type in the low byte (0xFF:
// none); a change is reported only when the pad has a sub type.
void PartyManager::UpdateMemberPadType(unsigned int pad)
{
	MemberData* const member = GetEnabledMemberData(pad);
	if (member != 0)
	{
		SlGamepad* const gamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[pad]);
		if (gamepad != 0)
		{
			unsigned int subType;
			const int type = gamepad->GetPadType(subType);
			member->m_padType = (type << 8) | subType;
		}
	}
}

bool PartyManager::HasMemberPadTypeChanged(unsigned int pad)
{
	const MemberData* const member = GetEnabledMemberData(pad);
	if (member != 0)
	{
		SlGamepad* const gamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[pad]);
		if (gamepad != 0)
		{
			unsigned int subType;
			const int type = gamepad->GetPadType(subType);
			if (subType != 0xFF && static_cast<int>((type << 8) | subType) != member->m_padType)
			{
				return true;
			}
		}
	}
	return false;
}

// an enabled member whose gamepad is there and reports a sub type
bool PartyManager::IsMemberPadPresent(unsigned int pad)
{
	if (GetEnabledMemberData(pad) != 0)
	{
		SlGamepad* const gamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[pad]);
		if (gamepad != 0)
		{
			unsigned int subType;
			gamepad->GetPadType(subType);
			if (subType != 0xFF)
			{
				return true;
			}
		}
	}
	return false;
}

int PartyManager::SignInFlow(int flow, bool silent, void (*callback)(void*, int))
{
	const unsigned int members = CountMemberNum();
	unsigned int highest = 0;
	int online = 0;
	int signedIn = 0;
	int signedOut = 0;
	int other = 0;
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	SumoUserManager& users = platform->m_userManager;
	for (int i = 0; i < static_cast<int>(members); ++i)
	{
		const unsigned int pad = GetPadIndexByCount(i);
		if (highest < pad)
		{
			highest = pad;
		}
		SumoUser* const user = users.GetUser(pad);
		if (user->GetStatus() == SumoUser::kStatus_Online && user->IsAllowedOnlinePlay() != 0)
		{
			++online;
		}
		else if (user->GetStatus() == SumoUser::kStatus_Local || user->GetStatus() == SumoUser::kStatus_SignedIn || user->GetStatus() == SumoUser::kStatus_Online)
		{
			++signedIn;
		}
		else if (user->GetStatus() == SumoUser::kStatus_NotSignedIn)
		{
			++signedOut;
		}
		else if (user->GetStatus() == SumoUser::kStatus_Other)
		{
			++other;
		}
	}
	int extra = 0;
	const int numUsers = platform->m_userManager.m_count;
	for (int i = 0; i < numUsers; ++i)
	{
		SumoUser* const user = users.GetUser(static_cast<unsigned int>(i));
		if (user == 0)
		{
			continue;
		}
		if (!IsMemberPadPresent(user->m_pImpl->m_pad) && (user->GetStatus() == SumoUser::kStatus_Local || user->GetStatus() == SumoUser::kStatus_SignedIn || user->GetStatus() == SumoUser::kStatus_Online))
		{
			++extra;
		}
	}
	int shown = static_cast<int>(highest) + 1 + extra;
	if (shown == 3 || 4 < shown)
	{
		shown = 4;
	}

	if (flow == kFlow_Platform)
	{
		const int result = platform->ShowSignInUI(1, 0);
		const char* text;
		switch (result)
		{
		case SumoPlatform::kSignIn_NoConnection:
		case SumoPlatform::kSignIn_NoConnection2:
		case SumoPlatform::kSignIn_NoConnection3:
			text = "kDIALOG_NETWORK_LOST_CONNECTION";
			break;
		case SumoPlatform::kSignIn_NotEnabled:
		case SumoPlatform::kSignIn_NotEnabled2:
			text = "kDIALOG_NOTGOLDENABLED";
			break;
		default:
			return kSignIn_Started;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash(text), callback, 0, -1, 0, 0, -1, 0);
		return kSignIn_Started;
	}

	SumoUser* const master = users.GetMasterUser();
	if (master != 0)
	{
		const bool signedInMaster = master->GetStatus() == SumoUser::kStatus_Online || master->GetStatus() == SumoUser::kStatus_Local;
		if (!signedInMaster || (master->IsAllowedOnlinePlay() == 0 && master->GetStatus() == SumoUser::kStatus_Online))
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NOTGOLDENABLED"), callback, 0, -1, 0, 0, -1, 0);
			return kSignIn_Stopped;
		}
	}
	if (online != 0 && signedIn == 0 && signedOut == 0)
	{
		return kSignIn_None;
	}
	const unsigned int quiet = silent ? 0x10 : 0;
	unsigned int mode;
	if (signedIn != 0 && online == 1)
	{
		if (signedOut == 0)
		{
			const int result = platform->ShowSignInUI(1, quiet + 8);
			return SignInErrorReport(result, reinterpret_cast<void*>(callback));
		}
		mode = quiet + 6;
	}
	else if (online == 0 || (signedOut == 0 && signedIn == 0))
	{
		if (other == 0)
		{
			if (signedIn == 0)
			{
				return kSignIn_Stopped;
			}
		}
		else if (signedIn == 0)
		{
			if (online != 0 || signedOut == 0)
			{
				return kSignIn_Stopped;
			}
			mode = quiet + 2;
			const int result = platform->ShowSignInUI(static_cast<unsigned int>(shown), mode);
			return SignInErrorReport(result, reinterpret_cast<void*>(callback));
		}
		if (online != 0)
		{
			return kSignIn_Stopped;
		}
		mode = quiet + 2;
	}
	else
	{
		mode = quiet + 6;
	}
	const int result = platform->ShowSignInUI(static_cast<unsigned int>(shown), mode);
	return SignInErrorReport(result, reinterpret_cast<void*>(callback));
}

bool PartyManager::AddMember(unsigned int pad)
{
	if (!ms_bInitialised || pad >= 4 || ms_padEnabled[pad] != 0)
	{
		return false;
	}
	ms_padEnabled[pad] = 1;
	UpdateMemberName(pad);
	UpdateMemberPadType(pad);
	if (static_cast<SlGamepad*>(g_InputDevicesByPad[pad]) != 0)
	{
		static_cast<SlGamepad*>(g_InputDevicesByPad[pad])->m_inUse = 1;
	}
	return true;
}

// The user callback Initialise registers: a user's change of kind 0 or 1 renews the name of its pad.
void PartyManager_OnUserEvent(SumoUserEvent* event)
{
	if (event->m_kind == 1 || event->m_kind == 0)
	{
		const unsigned int pad = event->m_user->m_pImpl->m_pad;
		if (pad < 4)
		{
			PartyManager::UpdateMemberName(pad);
		}
	}
}

// The first call sets the party up, with pad as its master. The members of the mask (the pad alone
// without one) are added.
void PartyManager::Initialise(unsigned int pad, unsigned int mask)
{
	if (mask == 0)
	{
		mask = 1u << pad;
	}
	if (!ms_bInitialised)
	{
		Reset();
		SumoPlatform::GetInstance()->m_userManager.AddUserCallbackFunc(PartyManager_OnUserEvent);
		ms_masterMember = pad;
		ms_bInitialised = true;
	}
	for (int i = 0; i < 4; ++i)
	{
		ms_memberData[i].m_character = -1;
		ms_memberData[i].m_offlineScore = 0;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		if ((mask & (1u << i)) != 0)
		{
			AddMember(i);
		}
	}
}

// Back to no members and no callback.
void PartyManager::Shutdown()
{
	SumoPlatform::GetInstance()->m_userManager.RemoveUserCallbackFunc(PartyManager_OnUserEvent);
	ms_bInitialised = false;
	ms_masterMember = 0;
	memset(ms_padEnabled, 0, sizeof(ms_padEnabled));
	for (unsigned int i = 0; i < 4; ++i)
	{
		ms_memberData[i].m_name[0] = 0;
		ms_memberData[i].m_padType = 0;
	}
}

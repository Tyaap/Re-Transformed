#include "Libraries/Race/Source/NetUtilAppImpl.h"
#include "SlMemory/Common/SlMemory.h"
#include "SuMTRand.h"
#include "PartyManager.h"

// the party member's name, empty while there is no party
const char* PartyManager_GetMemberNameIfReady(int member)
{
	if (!PartyManager::IsInitialised())
	{
		return "";
	}
	return PartyManager::GetMemberName(member);
}

// the party's master member, 0 while there is no party
unsigned char PartyManager_GetMasterMemberIfReady()
{
	if (!PartyManager::IsInitialised())
	{
		return 0;
	}
	return static_cast<unsigned char>(PartyManager::GetMasterMember());
}
// Libraries/Race/Source/NetUtilAppImpl.cpp -- the game's side of the SumoNet utility functions (the console
// build's file Libraries\Race\Source\NetUtilAppImpl.cpp: Net_GetRandInt, Net_GetRandFloat, ...).

namespace SumoNet
{
	unsigned int Net_GetRandInt()
	{
		return RandDraw.genrand_u32();
	}
}

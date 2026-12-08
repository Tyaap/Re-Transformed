#pragma once
#include "steam_api.h"

class CSteamID;

namespace SumoNet
{
class SteamAuthEntry
{
public:
	unsigned int m_time; // +0x0
	char m_unknown4[0x4];
	CSteamID m_user; // +0x8
};
}

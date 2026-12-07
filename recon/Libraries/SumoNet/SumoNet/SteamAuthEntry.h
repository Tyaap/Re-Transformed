#pragma once
#include "steam_api.h"

class CSteamID;

namespace SumoNet {
class SteamAuthEntry
{
public:
    unsigned long long m_time; // +0x0
    CSteamID m_user; // +0x8
};
}

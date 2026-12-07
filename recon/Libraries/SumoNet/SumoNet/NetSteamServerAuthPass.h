#pragma once
#include "NetMessage.h"

namespace SumoNet {
class NetSteamServerAuthPass : public SumoNet::NetMessage
{
public:
    NetSteamServerAuthPass() : SumoNet::NetMessage(5) {}
};
}

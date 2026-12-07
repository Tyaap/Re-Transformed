#pragma once
#include "NetMessage.h"

namespace SumoNet {
class NetSteamServerAuthFailed : public SumoNet::NetMessage
{
public:
    NetSteamServerAuthFailed() : SumoNet::NetMessage(4) {}
};
}

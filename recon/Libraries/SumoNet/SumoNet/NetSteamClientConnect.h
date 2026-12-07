#pragma once
#include "NetMessage.h"

namespace SumoNet {
class NetSteamClientConnect : public SumoNet::NetMessage
{
public:
    NetSteamClientConnect() : SumoNet::NetMessage(0) {}
};
}

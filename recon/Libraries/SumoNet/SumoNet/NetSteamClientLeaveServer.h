#pragma once
#include "NetMessage.h"

namespace SumoNet {
class NetSteamClientLeaveServer : public SumoNet::NetMessage
{
public:
    NetSteamClientLeaveServer() : SumoNet::NetMessage(2) {}
};
}

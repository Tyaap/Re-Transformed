#pragma once

namespace SumoNet { class NetMessage; }

namespace SumoNet {
class INetMessageFactory
{
public:
    virtual ~INetMessageFactory(); // 0x0070F650
    virtual SumoNet::NetMessage * CreateMessage(unsigned char) = 0;
    virtual void DestroyMessage(SumoNet::NetMessage*) = 0;
};
}

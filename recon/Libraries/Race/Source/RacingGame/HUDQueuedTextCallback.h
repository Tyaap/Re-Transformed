#pragma once

class CSizedStringGen;

namespace HUD {
class HUDQueuedTextCallback
{
public:
    virtual ~HUDQueuedTextCallback(); // 0x0076DCA0
    virtual void OnShow(float&, CSizedStringGen&, unsigned int) {} // 0x004EFBF0
};
}

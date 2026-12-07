#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnet.h"
#include "SeCore/Common/SeCallback.h"
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnetSetup.h"

class ServiceBase;

class ServiceFactory
{
public:
    ServiceBase * Create(unsigned int, void*);  // 0x007F92E0 [const]
};

class Racer;
class WeaponPodInstanceNode;

class AllStarCoinMagnet : public ::PickupMagnet
{
public:
    virtual ~AllStarCoinMagnet() {} // 0x007F9190
    virtual int IsPodAttractable(const WeaponPodInstanceNode&, const Racer&) override; // 0x006E6520

    AllStarCoinMagnet()  // 0x007F9170
        : PickupMagnet(&g_WeaponPodMagnetSetup_AllStarCoins)
    {
    }
};

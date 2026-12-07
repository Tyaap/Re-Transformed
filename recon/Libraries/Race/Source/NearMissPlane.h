#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

class Racer;
class SlXMLAttribute;

class NearMissPlane
{
public:
    static float ms_fAlignThreshold;  // 0x00B8D284
    static unsigned int ms_fMultiStuntLimit;  // 0x00B8D154
    static float ms_fMultiTimeThreshold;  // 0x00B8D280
    static float ms_fTimeThreshold;  // 0x00B8D214
    void Reset();  // 0x007B1D10
    static void Serialise(SlXMLAttribute*, unsigned int);  // 0x007B1D40
    NearMissPlane(Racer*);  // 0x007B1E10
    ~NearMissPlane();  // 0x007B1F00
    void Check(unsigned int);  // 0x007B1F70
    void Update(float);  // 0x007B20C0

    SlCollisionRay m_ray; // +0x0
    Racer * m_pRacer; // +0x250
    int m_nearMissSeen; // +0x254
    unsigned int m_coolDown; // +0x258
    unsigned int m_awardPending; // +0x25C
    unsigned int m_chainPending; // +0x260
    unsigned int m_chainCount; // +0x264
    int m_nextChainCount; // +0x268
};

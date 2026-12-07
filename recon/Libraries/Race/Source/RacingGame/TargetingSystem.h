#pragma once
#include "WeaponAutoAimSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "WeaponTargetLocator.h"
#include "Libraries/Race/Source/ServiceBase.h"
#include "Libraries/Race/Source/TargetingAir.h"

class Inventory;
class SeWindowNode;
class ViewportOverlayNodeRenderTaskData;
namespace SlSimdMath { class SlVector4; }

// base ViewportOverlayNodeRenderable at +0x14
class TargetingSystem : public ServiceBase, public ViewportOverlayNodeRenderable
{
public:
    virtual ~TargetingSystem(); // 0x008B8690
    virtual void InitialiseService(); // 0x008B7A70
    virtual void SetServiceObject(void*); // 0x008B7AB0
    virtual void UpdateService(float); // 0x008B8250

    int IsBlockedBetween(const SlSimdMath::SlVector4 &from, const SlSimdMath::SlVector4 &to, float *distance);  // 0x008B7BB0
    bool ProjectBoxToWindow(SeWindowNode *window, const SlAABB_CE &box, SlSimdMath::SlVector4 *minOut, SlSimdMath::SlVector4 *maxOut);  // 0x008B7CC0
    int GetTargetBox(SeWindowNode *window, Racer *racer, SlSimdMath::SlVector4 *minOut, SlSimdMath::SlVector4 *maxOut, float *distance);  // 0x008B8050
    void UpdateRenderData(ViewportOverlayNodeRenderTaskData *data);  // 0x008B8400 (the override; this is the renderable base at +0x14)

    TargetingSystem();  // 0x008B7AC0 [scored]
    // IsBlockedBetween(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float*);  // 0x008B7BB0
    // ProjectBoxToWindow(SeWindowNode*, const SlAABB_CE&, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*);  // 0x008B7CC0
    // GetTargetBox(SeWindowNode*, Racer*, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*, float*);  // 0x008B8050
    // ~TargetingSystem();  // 0x008B8120

    WeaponAutoAimSetup m_autoAimSetup; // +0x1C
    Racer * m_pRacer; // +0x74
    Racer * m_pTargetRacer; // +0x78
    Inventory * m_pInventory; // +0x7C
    int m_boxVisible; // +0x80
    SlCollisionRay m_ray; // +0x90
    int m_targetingAllowed; // +0x2E0
    int m_initialised; // +0x2E4
    WeaponTargetLocator m_targetLocator; // +0x2F0
    int m_locked; // +0x5C0
};

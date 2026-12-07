#pragma once
#include "SeCore/Common/SePtr.h"
#include "GenericWeaponEffect.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class Racer;
class VapourTrailParams;
namespace SlSimdMath { class SlVector4; }
namespace WeaponFx { class FxDefinitionGroup; }

class WeaponLauncherAllStarEffects
{
public:
    // The destructor: the two node pointers (+0x664, 8 bytes each) released, then the four effects.
    ~WeaponLauncherAllStarEffects()  // 0x00815AC0
    {
    }
    int OnLaunchRequested();  // 0x008AAD20 [const]
    int OnUpdatePendingLaunch();  // 0x008AAD70
    int IsAbleToReload(WeaponType) const;  // 0x008AADD0
    void DestroyEffects();  // 0x008AAE20
    void OnDestroy(unsigned int);  // 0x008AB010 [callgraph2]
    void OnCreate();  // 0x008AB050
    WeaponLauncherAllStarEffects();  // 0x008AB450 [callgraph2]
    void OnAllocate();  // 0x008AB510 [callgraph2]
    void UpdateModels(float, SlSimdMath::SlMatrix4&);  // 0x008AB790
    void OnReload();  // 0x008AB950 [callgraph2]
    int ReadyToDestroy();  // 0x008ABB10 [callgraph2]
    void Update(float);  // 0x008ABC70 [callgraph2]

    Racer * m_pRacer; // +0x0
    const WeaponFx::FxDefinitionGroup * m_pGroup; // +0x4
    GenericWeaponEffect m_commonEffect; // +0x8
    GenericWeaponEffect m_allocateEffect; // +0x19C
    GenericWeaponEffect m_reloadEffect; // +0x330
    GenericWeaponEffect m_expireEffect; // +0x4C4
    float m_countdown; // +0x658
    float m_trackRoll; // +0x65C
    const VapourTrailParams * m_pTrailParams; // +0x660
    SePtr<SeInstanceTransformNode > m_models[2]; // +0x664
    SlSimdMath::SlVector4 m_modelPositions[2]; // +0x680
    unsigned int m_numModels; // +0x6A0
    float m_modelRoll; // +0x6A4
};

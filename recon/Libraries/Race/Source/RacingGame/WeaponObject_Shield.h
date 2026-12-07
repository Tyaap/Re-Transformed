#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class GameEffectParticleSystem;
class SeInstanceEntityNode;
class SeInstanceTransformNode;
class SeNodeBase;
class WeaponLaunchProperties;
class WeaponObject;
class WeaponSetup_Shield;
namespace SlSimdMath { class SlVector4; }

class WeaponObject_Shield
{
public:
    virtual ~WeaponObject_Shield(); // 0x007E2310

    struct ShieldParams { ShieldParams(); ~ShieldParams(); float m_targetAngle[4]; float m_angle[4]; GameEffectParticleSystem *m_pHitFx; GameEffectParticleSystem *m_pAbsorbFx; SePtr<SeNodeBase > m_locator; };

    float GetDefaultScaleForVehicle();  // 0x007E1080
    void HandleEntityChange();  // 0x007E10C0
    int ForceGloveToBack();  // 0x007E1110
    void Destroy();  // 0x007E1140 [scored]
    void OnAbsorbWeapon();  // 0x007E16B0 [scored]
    void OnWorldUpdate(float);  // 0x007E1800
    void Update(float);  // 0x007E1840
    WeaponObject_Shield();  // 0x007E22D0
    void Init_Shield(WeaponLaunchProperties*);  // 0x007E23B0
    int Hit(const SlSimdMath::SlVector4&, unsigned int);  // 0x007E2570
    void AddParticleFX();  // 0x007E2940
    int ExtendTime(unsigned int);  // 0x007E2B10
    void AddEffects(int);  // 0x007E2BE0

    WeaponObject * m_pWeapon; // +0x10
    const WeaponSetup_Shield * m_pSetup; // +0x14
    SeInstanceTransformNode * m_pVehicleEntity; // +0x18
    int m_hitCount; // +0x1C
    int m_offPlayed; // +0x20
    int m_breakPlayed; // +0x24
    int m_numShields; // +0x28
    int m_snapAngles; // +0x2C
    int m_keepFullTime; // +0x30
    int m_caught; // +0x34
    int m_fadePlayed; // +0x38
    ShieldParams m_params; // +0x3C
    SlSimdMath::SlMatrix4 m_frames[4]; // +0x70
    int m_count; // +0x170
    SlSimdMath::SlMatrix4 m_shieldMatrix; // +0x180
    SeInstanceEntityNode * m_pRenderEntry; // +0x1C0
    GameEffectParticleSystem * m_pGloveFx; // +0x1C4
};

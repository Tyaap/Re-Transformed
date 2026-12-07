#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class GameEffectsManager;
class Racer;
class SeInstanceNode;
class SeInstanceTransformNode;
class SlRenderContext;
namespace SlSimdMath { class SlVector4; }

class GameEffect
{
public:
    // Guessed: the names, after the subclass whose constructor stores each (the other values unnamed). The kind of the effect, in m_kind.
    enum
    {
        kKind_ParticleSystem = 0x1,
        kKind_BoatWaterJet = 0x3,
        kKind_BoatWaterDriftSpray = 0x4,
        kKind_AirDust = 0x6,
        kKind_AirEngine = 0x7,
        kKind_CarTyreSmoke = 0xC,
        kKind_Animation = 0xD,
        kKind_SurfaceCollision = 0xF,
        kKind_Transform = 0x11,
        kKind_ImpactCollision = 0x12,
        kKind_AllStar = 0x13,
    };
    virtual ~GameEffect(); // 0x00758470
    virtual void Init(); // 0x0075B850
    virtual void OnPostIntegrate(float) {} // 0x0068CB30
    virtual void OnPostUpdate() {} // 0x0075B850
    virtual int Update(float); // 0x00586D10
    virtual void Destroy(); // 0x0075B850
    virtual void Start(float); // 0x00758450
    virtual void Stop(); // 0x00758460
    virtual void Render(); // 0x0075B850
    virtual void RenderTask(SlRenderContext&) {} // 0x0068CB30
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Attach(SeInstanceTransformNode*, SeInstanceTransformNode*, SlSimdMath::SlVector4*) {} // 0x004EFBF0
    virtual void Attach(SeInstanceTransformNode*, SlSimdMath::SlVector4&) {} // 0x0079C370
    virtual void Reparent(SeInstanceNode*) {} // 0x0068CB30
    virtual void Restart() {} // 0x0075B850
    virtual void SetDuration(float); // 0x0080D320

    GameEffect();  // 0x007583D0
    // ~GameEffect();  // 0x00758400
    SlSimdMath::SlVector4 LerpVec3(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float);  // 0x00758410

    char m_unknown4[0xC];
    unsigned int m_unknown10; // +0x10
    unsigned int m_unknown14; // +0x14
    unsigned int m_unknown18; // +0x18
    unsigned int m_unknown1C; // +0x1C
    char m_unknown20[0x10];
    bool m_isActive; // +0x30
    int m_kind; // +0x34
    Racer * m_pRacer; // +0x38
    GameEffectsManager * m_pManager; // +0x3C
    char m_finished; // +0x40
    float m_linger; // +0x44
    float m_duration; // +0x48
    float m_reparentTimer; // +0x4C
    float m_limboTime; // +0x50
};

#pragma once
#include "WaterWaveTypes.h"
#include "Water13SplashTypes.h"

namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
namespace Water13SurfaceWaves {
class Splash : public Water13Splash
{
public:
    virtual bool PreIntergrate(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &);
    virtual float GetHeight(const SlSimdMath::SlVector4 &) const;
    virtual void Apply(const SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &) const;
    virtual void Apply(const Water13Renderable_Platform::SimulationJobData &) const;
    virtual unsigned int GetClassUid() const;
    virtual const void *GetRenderData() const;
    Splash(const Water13SurfaceWaves::Definition &definition);
    void OnUpdateDefinition(const Water13SurfaceWaves::Definition &definition, float blendTime);
    void UpdateWaveConstants();
    void OnUpdate(void *data);
    // GetClassUid() const;  // 0x0046BB10
    // GetRenderData() const;  // 0x0046BB30
    // Splash(const Water13SurfaceWaves::Definition&);  // 0x0046C190
    // OnUpdateDefinition(const Water13SurfaceWaves::Definition&, float);  // 0x0046C210
    // UpdateWaveConstants();  // 0x0046C380
    // PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0046C570
    // OnUpdate(void*);  // 0x0046C790
    // GetHeight(const SlSimdMath::SlVector4&) const;  // 0x0046C7B0
    // Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const;  // 0x0046CAD0
    // Apply(const Water13Renderable_Platform::SimulationJobData&) const;  // 0x0046D0C0

    SlSimdMath::SlVector4 m_renderData; // +0x10
    SlSimdMath::SlVector4 m_halfAmplitude; // +0x20
    SlSimdMath::SlVector4 m_heightScale; // +0x30
    SlSimdMath::SlVector4 m_slopeCos; // +0x40
    SlSimdMath::SlVector4 m_slopeSin; // +0x50
    SlSimdMath::SlVector4 m_directionCos; // +0x60
    SlSimdMath::SlVector4 m_directionSin; // +0x70
    SlSimdMath::SlVector4 m_renderPhase; // +0x80
    SlSimdMath::SlVector4 m_frequency; // +0x90
    SlSimdMath::SlVector4 m_steepnessLanes[3]; // +0xA0
    SlSimdMath::SlVector4 m_steepnessScale; // +0xD0
    SlSimdMath::SlVector4 m_halfSteepnessScale; // +0xE0
    SlSimdMath::SlVector4 m_time; // +0xF0
    SlSimdMath::SlVector4 m_phase; // +0x100
    SlSimdMath::SlVector4 m_blendRate; // +0x110
    SlSimdMath::SlVector4 m_blendTimers; // +0x120
    SlSimdMath::SlVector4 m_amplitude; // +0x130
    SlSimdMath::SlVector4 m_phaseSpeed; // +0x140
    unsigned int m_steepnessMasks[3]; // +0x150
    SlSimdMath::SlVector4 m_targetDirectionCos; // +0x160
    SlSimdMath::SlVector4 m_targetDirectionSin; // +0x170
    SlSimdMath::SlVector4 m_targetFrequency; // +0x180
    SlSimdMath::SlVector4 m_targetAmplitude; // +0x190
    SlSimdMath::SlVector4 m_targetPhaseSpeed; // +0x1A0
    unsigned int m_targetSteepnessMasks[3]; // +0x1B0
};
}

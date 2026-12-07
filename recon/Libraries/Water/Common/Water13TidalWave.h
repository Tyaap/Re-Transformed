#pragma once
#include "Water13SplashDefinition.h"
#include "Water13SplashTypes.h"

namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
namespace Water13TidalWave {
class Splash : public Water13Splash
{
public:
    virtual bool PreIntergrate(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &);
    virtual float GetHeight(const SlSimdMath::SlVector4 &) const;
    virtual void Apply(const SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &) const;
    virtual void Apply(const Water13Renderable_Platform::SimulationJobData &) const;
    virtual unsigned int GetClassUid() const;
    virtual const void *GetRenderData() const;
    struct UpdateData { SlSimdMath::SlVector4 m_position; SlSimdMath::SlVector4 m_height; };
    void OnUpdate(void *task);
    Splash(const Water13TidalWave::Definition &definition, const SlSimdMath::SlVector4 &coordinate);
    // GetClassUid() const;  // 0x0046B180
    // Splash(const Water13TidalWave::Definition&, const SlSimdMath::SlVector4&);  // 0x0046B1A0
    // PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0046B460
    // OnUpdate(void*);  // 0x0046B5A0
    // GetHeight(const SlSimdMath::SlVector4&) const;  // 0x0046B5C0
    // Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const;  // 0x0046B610
    // Apply(const Water13Renderable_Platform::SimulationJobData&) const;  // 0x0046B8C0

    SlSimdMath::SlVector4 m_renderData; // +0x10
    SlSimdMath::SlVector4 m_widthScale; // +0x20
    SlSimdMath::SlVector4 m_powers; // +0x30
    SlSimdMath::SlVector4 m_renderHeight; // +0x40
    SlSimdMath::SlVector4 m_widths; // +0x50
    SlSimdMath::SlVector4 m_plane; // +0x60
    SlSimdMath::SlVector4 m_height; // +0x70
    SlSimdMath::SlVector4 m_slopeScale; // +0x80
    SlSimdMath::SlVector4 m_velocity; // +0x90
    SlSimdMath::SlVector4 m_age; // +0xA0
    SlSimdMath::SlVector4 m_envelopeRates; // +0xB0
    SlSimdMath::SlVector4 m_envelopeBases; // +0xC0
    SlSimdMath::SlVector4 m_envelopeTimes; // +0xD0
    SlSimdMath::SlVector4 m_previousPlane; // +0xE0
    SlSimdMath::SlVector4 m_previousHeight; // +0xF0
    SlSimdMath::SlVector4 m_planeVelocity; // +0x100
};
}

#pragma once
#include "Water13SplashDefinition.h"
#include "Water13SplashTypes.h"

namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
namespace Water13CircularSplash {
class Splash : public Water13Splash
{
public:
    virtual bool PreIntergrate(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &);
    virtual float GetHeight(const SlSimdMath::SlVector4 &) const;
    virtual void Apply(const SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &) const;
    virtual void Apply(const Water13Renderable_Platform::SimulationJobData &) const;
    virtual unsigned int GetClassUid() const;
    virtual const void *GetRenderData() const;
    Splash(const Water13CircularSplash::Definition &definition, const SlSimdMath::SlVector4 &coordinate);
    void OnUpdate(void *task);
    // GetClassUid() const;  // 0x0046A480
    // Splash(const Water13CircularSplash::Definition&, const SlSimdMath::SlVector4&);  // 0x0046A4A0
    // PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0046A5D0
    // GetHeight(const SlSimdMath::SlVector4&) const;  // 0x0046A6E0
    // Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const;  // 0x0046A820
    // Apply(const Water13Renderable_Platform::SimulationJobData&) const;  // 0x0046AE60
    // ~Splash();  // 0x0046C1D0

    SlSimdMath::SlVector4 m_renderData; // +0x10
    SlSimdMath::SlVector4 m_coefficients; // +0x20
    SlSimdMath::SlVector4 m_centre; // +0x30
    SlSimdMath::SlVector4 m_state; // +0x40
    SlSimdMath::SlVector4 m_decay; // +0x50
    SlSimdMath::SlVector4 m_range; // +0x60
    SlSimdMath::SlVector4 m_damping; // +0x70
};
}

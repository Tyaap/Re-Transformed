#pragma once
#include "Water13SplashDefinition.h"
#include "Water13SplashTypes.h"

namespace SlSimdMath { class SlVector4; }

namespace Water13CircularSplash
{
class Splash : public Water13Splash
{
public:
	virtual bool PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0046A5D0
	virtual float GetHeight(const SlSimdMath::SlVector4&) const;  // 0x0046A6E0
	virtual void Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const;
	virtual void Apply(const Water13Renderable_Platform::SimulationJobData&) const;
	virtual unsigned int GetClassUid() const;  // 0x0046A480
	virtual const void* GetRenderData() const;
	Splash(const Water13CircularSplash::Definition& definition, const SlSimdMath::SlVector4& coordinate);  // 0x0046A4A0
	void OnUpdate(void* task);

	SlSimdMath::SlVector4 m_renderData; // +0x10
	SlSimdMath::SlVector4 m_coefficients; // +0x20
	SlSimdMath::SlVector4 m_centre; // +0x30
	SlSimdMath::SlVector4 m_state; // +0x40
	SlSimdMath::SlVector4 m_decay; // +0x50
	SlSimdMath::SlVector4 m_range; // +0x60
	SlSimdMath::SlVector4 m_damping; // +0x70
	// not in the original: the render thread's copy of the state's rate (the ring is drawn moved back to the
	// frame's time by it)
	SlSimdMath::SlVector4 m_renderDecay;
};
}

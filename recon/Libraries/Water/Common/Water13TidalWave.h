#pragma once
#include "Water13SplashDefinition.h"
#include "Water13SplashTypes.h"

namespace SlSimdMath { class SlVector4; }

namespace Water13TidalWave
{
class Splash : public Water13Splash
{
public:
	virtual bool PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0046B460
	virtual float GetHeight(const SlSimdMath::SlVector4&) const;  // 0x0046B5C0
	virtual void Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const;
	virtual void Apply(const Water13Renderable_Platform::SimulationJobData&) const;
	virtual unsigned int GetClassUid() const;  // 0x0046B180
	virtual const void* GetRenderData() const;
	struct UpdateData
	{
		SlSimdMath::SlVector4 m_position;
		SlSimdMath::SlVector4 m_height;
		SlSimdMath::SlVector4 m_velocity;  // not in the original
	};
	void OnUpdate(void* task);  // 0x0046B5A0
	Splash(const Water13TidalWave::Definition& definition, const SlSimdMath::SlVector4& coordinate);  // 0x0046B1A0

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
	// not in the original: the render thread's copy of the plane's velocity (the wave is drawn moved back to the
	// frame's time by it)
	SlSimdMath::SlVector4 m_renderVelocity;
};
}

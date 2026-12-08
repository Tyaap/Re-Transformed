#pragma once
// Water13Splash: a disturbance of a water simulation (the original's Water13Splash; every other function pure).
// The kinds are Water13CircularSplash::Splash, Water13TidalWave::Splash and
// Water13SurfaceWaves::Splash.
// A splash is on two lists: the simulation's (linked through m_pNext; the simulation makes and lists it) and
// its renderable's (linked through m_pNextRendered; added by a render task, which also deletes it).
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

class Water13Splash
{
public:
	virtual ~Water13Splash();  // 0x0046A5C0
	virtual bool PreIntergrate(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&) = 0;   // false: it is finished
	virtual float GetHeight(const SlSimdMath::SlVector4&) const = 0;
	virtual void Apply(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&) const = 0;
	virtual void Apply(const Water13Renderable_Platform::SimulationJobData&) const = 0;
	virtual unsigned int GetClassUid() const = 0;
	// every kind returns its render data
	virtual const void* GetRenderData() const = 0;

	Water13Splash* m_pNext; // +0x04 the simulation's list
	Water13Splash* m_pNextRendered; // +0x08 the renderable's list
};

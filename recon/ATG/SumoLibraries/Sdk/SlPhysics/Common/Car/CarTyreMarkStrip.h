#pragma once

namespace SlSimdMath { class SlVector4; }

class CarTyreMarkSegment
{
public:
	virtual ~CarTyreMarkSegment(); // 0x00811790
	virtual bool OnAddWidth(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, float) = 0;
	virtual void OnContinueFrom(CarTyreMarkSegment*) = 0;
	virtual int OnDecay(float) = 0;
	virtual void OnRenderSurfaceChanged() = 0;
	// Not in the original: a provisional newest point drawn past the accepted ones until the next accepted point or
	// the next tip replaces it (CarTyreMarks::UpdateWheelTip); the base draws none
	virtual void OnSetTip(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, float) {}
	virtual void OnClearTip() {}

	CarTyreMarkSegment* m_pNext; // +0x4
	unsigned int m_surface; // +0x8
	unsigned int m_maxPoints; // +0xC
	unsigned int m_numPoints; // +0x10
};

// a wheel's strip of tyre marks: the newest segment (older ones follow through m_pNext) and whether
// the strip is being drawn (cleared when it breaks, so the next point starts a new segment)
struct Strip
{
	CarTyreMarkSegment* first;
	int drawing;
};

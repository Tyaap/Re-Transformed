#pragma once
#include "SeCore/Common/SeTickRate.h"

class SlXMLAttribute;

class RuCameraComponentElevationDef
{
public:
	RuCameraComponentElevationDef()
	{
		m_fMinOffset = -0.2f;
		m_fMaxOffset = 0.75f;
		m_calculateElevationOffset = 0;
		m_showDebugGraph = 0;
		m_fStepSize = 5.0f;
		m_useTrackDirection = 0;
		m_useRacerVelocity = 1;
		m_fStartDist = 20.0f;
		m_uNumSegments = 12;
		m_uHistoryLength = 10;
	}
	void Serialise(SlXMLAttribute* parent, unsigned int flags);  // 0x008B87B0

	unsigned int m_calculateElevationOffset; // +0x0
	unsigned int m_useTrackDirection; // +0x4
	unsigned int m_useRacerVelocity; // +0x8
	unsigned int m_showDebugGraph; // +0xC
	float m_fMinOffset; // +0x10
	float m_fMaxOffset; // +0x14
	unsigned int m_uNumSegments; // +0x18
	unsigned int m_uHistoryLength; // +0x1C
	float m_fStepSize; // +0x20
	float m_fStartDist; // +0x24
};

class Racer;
class SlCameraSubject;

class RuCameraComponentElevationInstance
{
public:
	float CalcOffsetElevation(const RuCameraComponentElevationDef& definition, float elevation);  // 0x008B88D0
	RuCameraComponentElevationInstance();  // 0x008B8930
	void Update(float dt, Racer* racer, const SlCameraSubject* subject, unsigned int reset, const RuCameraComponentElevationDef& definition);  // 0x008B8960

	float m_elevationOffset; // +0x0
	float m_samples[32]; // +0x4
	char m_unknown84[0x80];
	// (the original's 32 samples, one a 60 Hz tick: one a tick here, for the same time)
	enum { kMaxHistory = 32 * (SeTickRate::kMaxRate / SeTickRate::kBaseRate) };
	float m_history[kMaxHistory]; // +0x104
};

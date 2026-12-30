#include "iSEngAuSim.h"
#include "SeCore/Common/SeTickRate.h"
#include <float.h>

// The revs an engine's sound follows. Unlike the original's, it goes by the time (the same revs at any tick rate), and
// leaves out what no vehicle has a sound for: the blow-off valve with the turbo's load, the exhaust's bangs, the gears'
// own sounds and the start and stop sequences.

extern const iSEngAuSimConfig g_iSEngAuSim_DefaultConfig =
{
	{ { 0.0f, 0.1f, 0.0f, 12.0f },{ 0.1f, 0.2f, -0.5f, 6.5f },{ 0.2f, 0.3f, -0.4f, 4.25f },{ 0.3f, 0.45f, -0.3f, 3.5f },
	 { 0.45f, 0.7f, -0.2f, 2.0f },{ 0.7f, 1.0f, -0.1f, 1.1f },{ 0.0f, 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, 0.0f, 1.0f } },
	6,                                      // m_numGears
	1000.0f, 7500.0f,                       // m_rPMMin, m_rPMMax
	5.0f, 1.0f,                             // m_gameAccelRate, m_gameSpeedScale
	0.95f, 0.95f, 0.95f, 0.95f,             // the rpm and throttle lerps
	100, 10, 16, 10, 16, 20,                // m_blatDelayTime .. m_gearSyncTime (ms)
	200.0f, 300.0f, 300.0f,                 // the gear change rpm drops and overthrows
	65000.0f, 150000.0f,                    // m_superChargerMaxRPM, m_turboChargerMaxRPM
	0.002f, 0.001f,                         // the turbo charger lerps per ms
	0.057f, 0.01f, 0.001f,                  // m_blatDecayPerMs, m_blatLerpDown, m_blatLerpUp
	75.0f                                   // m_blatMaxPercent
};  // 0x00A3AC68

namespace
{
	// Guessed: the names (the config time each runs). A gear change's phases, in m_iShiftState.
	enum
	{
		kShift_None,
		kShift_Change,
		kShift_Pause,
		kShift_Sync,
		kShift_Settle
	};

	// the original counted 16 whole milliseconds an update: the config's times and rates are in those
	const unsigned int kUpdateMs = 16;
	const float kMsPerSecond = static_cast<float>(SeTickRate::kBaseRate * kUpdateMs);
}

unsigned int iSEngAuSim::GetCurveSegment(float position) const
{
	if (!(position > 0.0f))
	{
		position = 0.0f;
	}
	else if (!(position < 1.0f))
	{
		position = 1.0f;
	}
	const unsigned int count = m_pConfig->m_numGears;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (position < m_pConfig->m_gears[i].m_speedMax)
		{
			return i;
		}
	}
	return count - 1;
}

void iSEngAuSim::computeRpmRanges()
{
	float value = 0.0f;
	m_fCurveMin = FLT_MAX;
	m_fCurveMax = -FLT_MAX;
	const iSEngAuSimConfig::Gear* const end = m_pConfig->m_gears + m_pConfig->m_numGears;
	for (const iSEngAuSimConfig::Gear* segment = m_pConfig->m_gears; segment < end; ++segment)
	{
		value += segment->m_offset;
		m_fCurveMin = m_fCurveMin < value ? m_fCurveMin : value;
		m_fCurveMax = m_fCurveMax > value ? m_fCurveMax : value;
		value += (segment->m_speedMax - segment->m_speedMin) * segment->m_slope;
		m_fCurveMin = m_fCurveMin < value ? m_fCurveMin : value;
		m_fCurveMax = m_fCurveMax > value ? m_fCurveMax : value;
	}
}

// the engine speed to report: the gear change's while one is under way, else the simulated rpm
float iSEngAuSim::getRpm()
{
	return m_iShiftState != kShift_None ? m_fShiftRpm : m_fRpm;
}

iSEngAuSim::iSEngAuSim(const iSEngAuSimConfig* config)
{
	m_pConfig = config != 0 && config->m_numGears != 0 ? config : &g_iSEngAuSim_DefaultConfig;
	m_fEnginePos = 0.0f;
	m_fRpm = m_pConfig->m_rPMMin;
	m_fLastRpm = 0.0f;
	m_fRevDirection = 0.0f;
	m_fRevDirectionTarget = 0.0f;
	m_iShiftState = kShift_None;
	m_uLastGear = 0;
	computeRpmRanges();
}

// the next phase of the gear change: the rpm goes from where it is to toRpm
void iSEngAuSim::StartShiftPhase(int state, float toRpm, unsigned int ms)
{
	m_iShiftState = state;
	m_uShiftMs = ms;
	m_fShiftTimer = 0.0f;
	m_fShiftFromRpm = m_fShiftRpm;
	m_fShiftToRpm = toRpm;
}

// the rpm dips and recovers over a few phases whenever the curve segment ("gear") under the engine position changes
void iSEngAuSim::UpdateGearChange(float dt)
{
	const iSEngAuSimConfig& config = *m_pConfig;
	const unsigned int gear = GetCurveSegment(m_fEnginePos);
	if (gear != m_uLastGear)
	{
		m_bShiftUp = gear > m_uLastGear;
		m_uLastGear = gear;
		m_fShiftRpm = m_fLastRpm;
		if (m_bShiftUp)
		{
			StartShiftPhase(kShift_Change, m_fRpm - config.m_gearUpRPMOverthrow, config.m_gearUpChangeTime);
		}
		else
		{
			StartShiftPhase(kShift_Change, m_fLastRpm - config.m_gearDownInitialRPMDrop, config.m_gearDownChangeTime);
		}
		return;
	}
	if (m_iShiftState == kShift_None)
	{
		return;
	}
	// a phase ended at the original's first update past its time, with the rpm as far as the update before had brought it
	m_fShiftTimer += dt * kMsPerSecond;
	const float last = static_cast<float>(m_uShiftMs / kUpdateMs * kUpdateMs);
	if (m_uShiftMs != 0)
	{
		const float t = (m_fShiftTimer < last ? m_fShiftTimer : last) / static_cast<float>(m_uShiftMs);
		m_fShiftRpm = m_fShiftFromRpm + (m_fShiftToRpm - m_fShiftFromRpm) * t;
	}
	if (m_fShiftTimer < last + kUpdateMs - 0.5f)
	{
		return;
	}
	switch (m_iShiftState)
	{
	case kShift_Change:
		StartShiftPhase(kShift_Pause, m_fShiftRpm, m_bShiftUp ? config.m_gearUpPauseTime : config.m_gearDownPauseTime);
		break;
	case kShift_Pause:
		StartShiftPhase(kShift_Sync, m_bShiftUp ? m_fRpm : m_fRpm + config.m_gearDownRPMOverthrow, config.m_gearSyncTime);
		break;
	case kShift_Sync:
		StartShiftPhase(kShift_Settle, m_fRpm, m_bShiftUp ? 0 : config.m_gearSyncTime);
		break;
	case kShift_Settle:
		m_iShiftState = kShift_None;
		break;
	}
}

float iSEngAuSim::EvaluateCurve(float position) const
{
	float t;
	if (!(position > 0.0f))
	{
		t = 0.0f;
	}
	else if (!(position < 1.0f))
	{
		t = 1.0f;
	}
	else
	{
		t = position;
	}
	const iSEngAuSimConfig::Gear* segment = m_pConfig->m_gears;
	const iSEngAuSimConfig::Gear* const current = segment + GetCurveSegment(t);
	float value = (t - current->m_speedMin) * current->m_slope + current->m_offset;
	for (; segment < current; ++segment)
	{
		value = (segment->m_speedMax - segment->m_speedMin) * segment->m_slope + segment->m_offset + value;
	}
	return value;
}

float iSEngAuSim::PositionToRpm(float position) const
{
	const float value = (EvaluateCurve(position) - m_fCurveMin) / (m_fCurveMax - m_fCurveMin);
	float t;
	if (!(value > 0.0f))
	{
		t = 0.0f;
	}
	else if (!(value < 1.0f))
	{
		t = 1.0f;
	}
	else
	{
		t = value;
	}
	return (m_pConfig->m_rPMMax - m_pConfig->m_rPMMin) * t + m_pConfig->m_rPMMin;
}

// The engine's position goes to where the throttle and the drag, less the faster the vehicle, balance (the original
// stepped the same equation), and stands during a gear change. The revs' direction follows whether they rise.
void iSEngAuSim::Update(float dt, float speed, float drive)
{
	if (m_iShiftState == kShift_None)
	{
		const float drag = 1.0f / (speed * speed * m_pConfig->m_gameSpeedScale * 1024.0f + 1.0f);
		float target = drive / (m_pConfig->m_gameAccelRate * 1024.0f * drag);
		target = target > 0.0f ? (target < 1.0f ? target : 1.0f) : 0.0f;
		m_fEnginePos += (target - m_fEnginePos) * SeTickRate::FractionPerSecond(drag * kMsPerSecond, dt);
		m_fRpm = PositionToRpm(m_fEnginePos);
	}
	UpdateGearChange(dt);
	if (m_fRpm != m_fLastRpm)
	{
		m_fRevDirectionTarget = m_fRpm > m_fLastRpm ? 1.0f : 0.0f;
	}
	m_fRevDirection += (m_fRevDirectionTarget - m_fRevDirection) * SeTickRate::FractionOfShare(0.2f, dt);
	m_fLastRpm = m_fRpm;
}

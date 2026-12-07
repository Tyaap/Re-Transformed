// Guessed: every member and helper name not in the
#include "SlMemory/Common/SlMemory.h"
#include "iSEngAuSim.h"
#include <math.h>
#include <stdlib.h>
#include <float.h>

// prints in debug builds.
void iSEngAuSim_DebugPrintf(const char* format, ...)
{
}

float iSEngAuSim_Clamp(float value, float low, float high);

extern const ::iSEngAuSimConfig g_iSEngAuSim_DefaultConfig =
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
};                                                                          // 0x00A3AC68
extern const char* g_iSEngAuSim_EventNames[5] = { "iSEngAuSim_Event_PlayBlat", "iSEngAuSim_Event_GearDown", "iSEngAuSim_Event_GearUp", "iSEngAuSim_Event_BOVStart", "iSEngAuSim_Event_BOVStop" }; // 0x00BB3C94  "iSEngAuSim_Event_PlayBlat", ...
float g_iSEngAuSim_BOVMinLoad = 50000.0f;                             // 0x00BB3CA8  (50000)
float g_iSEngAuSim_LoadDropStep = -20.0f;                             // 0x00BB3CAC  (-20)
float g_iSEngAuSim_LoadRiseStep = 20.0f;             // 0x00BB3CB0  (20)

namespace
{
	enum
	{
		kEvent_PlayBlat,
		kEvent_GearDown,
		kEvent_GearUp,
		kEvent_BOVStart,
		kEvent_BOVStop,
		kNumEvents
	};

	// Guessed: the names (the config time each runs). A gear change, in m_iGearUpState / m_iGearDownState.
	enum
	{
		kShift_None = 0,
		kShift_Start = 1,
		kShift_Change = 2,
		kShift_Pause = 3,
		kShift_Sync = 4,
		kShift_Settle = 5
	};

	// Guessed: the names. The blat, in m_iBlatState: Trigger on a falling rpm, then its chance decays;
	// Rising while the rpm climbs.
	enum
	{
		kBlat_Idle = 0,
		kBlat_Trigger = 1,
		kBlat_Decay = 2,
		kBlat_Rising = 3
	};

	// Guessed: the names. The turbo load's direction, in m_iLoadState: the blow-off valve starts when Rising
	// turns Falling and stops when Falling turns Rising.
	enum
	{
		kLoad_Steady = 0,
		kLoad_Rising = 1,
		kLoad_Falling = 2
	};
}

float iSEngAuSim_Clamp(float value, float low, float high)
{
	if (value > low)
	{
		low = value;
	}
	if (!(high > low))
	{
		return high;
	}
	return low;
}

void iSEngAuSim::UpdateStartStop(unsigned int)
{
	if (m_bStartRequested == 1)
	{
		m_iStartSeq = 1;
		m_bStartRequested = 0;
	}
	else if (m_bStopRequested == 1)
	{
		m_iStopSeq = 1;
		m_bStopRequested = 0;
	}
	if (m_iStartSeq != 0)
	{
		switch (m_iStartSeq)
		{
		case 1:
			m_iStartSeq = 2;
			return;
		case 2:
			m_iStartSeq = 3;
			return;
		case 3:
			m_iStartSeq = 4;
			return;
		case 4:
			m_iStartSeq = 5;
			return;
		case 5:
			m_iStartSeq = 6;
			return;
		case 6:
			m_iStartSeq = 0;
			return;
		}
		return;
	}
	if (m_iStopSeq != 0)
	{
		switch (m_iStopSeq)
		{
		case 1:
			m_iStopSeq = 2;
			break;
		case 2:
			m_iStopSeq = 3;
			break;
		case 3:
			m_iStopSeq = 0;
			break;
		}
	}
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
	const ::iSEngAuSimConfig::Gear* const end = m_pConfig->m_gears + m_pConfig->m_numGears;
	for (const ::iSEngAuSimConfig::Gear* segment = m_pConfig->m_gears; segment < end; ++segment)
	{
		value += segment->m_offset;
		m_fCurveMin = m_fCurveMin < value ? m_fCurveMin : value;
		m_fCurveMax = m_fCurveMax > value ? m_fCurveMax : value;
		value += (segment->m_speedMax - segment->m_speedMin) * segment->m_slope;
		m_fCurveMin = m_fCurveMin < value ? m_fCurveMin : value;
		m_fCurveMax = m_fCurveMax > value ? m_fCurveMax : value;
	}
}
void iSEngAuSim::TriggerEvent(int event, float value1, float value2, float value3, float value4)
{
	iSEngAuSim_DebugPrintf("TriggerEvent: %s 1.%f 2.%f 3.%f 4.%f\n", g_iSEngAuSim_EventNames[event],
		static_cast<double>(value1), static_cast<double>(value2), static_cast<double>(value3),
		static_cast<double>(value4));
	m_eventFlags[event] = 1;
	m_eventValues[event][0] = value1;
	m_eventValues[event][1] = value2;
	m_eventValues[event][2] = value3;
	m_eventValues[event][3] = value4;
}

// the engine speed to report: the held shift rpm while a gear change is under way, else the
// simulated rpm
float iSEngAuSim::getRpm()
{
	if (m_iGearUpState != kShift_None || m_iGearDownState != kShift_None)
	{
		return m_fShiftRpm;
	}
	return m_fRpm;
}

iSEngAuSim::iSEngAuSim(const ::iSEngAuSimConfig* config)
{
	m_fEnginePos = 0.0f;
	m_fLastRpm = 0.0f;
	m_fThrottle = 0.0f;
	m_pConfig = config;
	m_fRevDirection = 0.0f;
	m_iStartSeq = 0;
	m_fRevDirectionTarget = 0.0f;
	m_iStopSeq = 0;
	m_iGearDownState = kShift_None;
	m_fThrottleScale = 1.0f;
	m_iGearUpState = kShift_None;
	m_iLoadState = kLoad_Steady;
	m_iBlatState = kBlat_Idle;
	m_bBlatActive = 0;
	m_fPitch = 0.0f;
	m_unknown2C = 0.0f;
	m_fLoad = 0.0f;
	m_fBlatTimer = 0.0f;
	m_unknownAC = 0.0f;
	m_fLastRevDirection = 0.0f;
	m_fLastGear = 0.0f;
	m_fBlatChance = 0.0f;
	m_fSmoothedRpm = 0.0f;
	if (config == 0 || config->m_numGears == 0)
	{
		m_pConfig = &g_iSEngAuSim_DefaultConfig;
	}
	m_fRpm = m_pConfig->m_rPMMin;
	computeRpmRanges();
	for (int i = 0; i < kNumEvents; ++i)
	{
		m_eventFlags[i] = 0;
		float* const values = m_eventValues[i];
		values[0] = 0.0f;
		values[1] = 0.0f;
		values[2] = 0.0f;
		values[3] = 0.0f;
	}
}

// after the revs drop sharply, a random blip ("blat") is played now and then
void iSEngAuSim::UpdateBlat(unsigned int dtMs)
{
	float rpm;
	if (m_iGearUpState != kShift_None)
	{
		rpm = m_fShiftRpm;
	}
	else if (m_iGearDownState != kShift_None)
	{
		rpm = m_fShiftRpm;
	}
	else
	{
		rpm = m_fRpm;
	}
	const float direction = m_fRevDirection;
	const ::iSEngAuSimConfig& config = *m_pConfig;
	const float change = direction - m_fLastRevDirection;
	const float dt = static_cast<float>(dtMs);
	float decay = dt * config.m_blatDecayPerMs;
	if (decay > 1.0f)
	{
		decay = 1.0f;
	}
	float smoothed = m_fSmoothedRpm;
	if (smoothed != rpm)
	{
		const float rate = rpm - smoothed <= 0.0f ? config.m_blatLerpDown : config.m_blatLerpUp;
		smoothed = (rpm - smoothed) * rate * dt + smoothed;
	}
	m_fSmoothedRpm = smoothed;
	const float maxRpm = config.m_rPMMax;
	switch (m_iBlatState)
	{
	case kBlat_Idle:
		if (change > 0.05f)
		{
			m_iBlatState = kBlat_Rising;
		}
		else if (change < -0.05f)
		{
			m_iBlatState = kBlat_Trigger;
		}
		break;
	case kBlat_Trigger:
		m_iBlatState = kBlat_Decay;
		m_fBlatChance = config.m_blatMaxPercent * (smoothed / maxRpm);
		break;
	case kBlat_Decay:
	{
		const float chance = m_fBlatChance;
		m_fBlatChance = decay * chance;
		if (decay * chance < 0.0f)
		{
			m_fBlatChance = 0.0f;
		}
		if (change > 0.05f)
		{
			m_iBlatState = kBlat_Rising;
		}
		break;
	}
	case kBlat_Rising:
		m_fBlatChance = 0.0f;
		if (change < -0.05f)
		{
			m_iBlatState = kBlat_Trigger;
		}
		break;
	}
	if (m_bBlatActive == 0)
	{
		const float roll = static_cast<float>(rand() % 1000) / 10.0f;
		m_bBlatActive = roll < m_fBlatChance;
		if (roll < m_fBlatChance)
		{
			TriggerEvent(kEvent_PlayBlat, (1.0f - rpm / m_pConfig->m_rPMMax) * 2400.0f, 0.0f, 0.0f, 0.0f);
			m_fBlatTimer = static_cast<float>(m_pConfig->m_blatDelayTime);
		}
		m_fLastRevDirection = direction;
	}
	else
	{
		const float timer = m_fBlatTimer - dt;
		m_fBlatTimer = timer;
		m_fLastRevDirection = direction;
		if (timer <= 0.0f)
		{
			m_bBlatActive = 0;
		}
	}
}

// the rpm and throttle dip and recover over a few phases whenever the curve segment ("gear")
// under the engine position changes
void iSEngAuSim::UpdateGearChange(unsigned int dtMs)
{
	const float gear = static_cast<float>(static_cast<int>(GetCurveSegment(m_fEnginePos)));
	m_fGear = gear;
	if (m_fLastGear != gear)
	{
		if (m_fLastGear < gear)
		{
			m_fShiftFromRpm = m_fLastRpm;
			m_fShiftToRpm = m_fRpm - m_pConfig->m_gearUpRPMOverthrow;
			m_iGearUpState = kShift_Start;
			m_fShiftRpmRange = m_fShiftFromRpm - m_fShiftToRpm;
			m_fShiftRpm = m_fLastRpm;
			m_fShiftFromThrottle = m_fThrottle;
			m_fShiftToThrottle = 0.5f;
			m_fShiftThrottle = m_fThrottle;
			m_fShiftThrottleRange = m_fShiftFromThrottle - 0.5f;
			iSEngAuSim_DebugPrintf("Gear %i to %i Up at RPM:%0.2f lastRPM:%0.2f\n", static_cast<int>(m_fLastGear),
				static_cast<int>(gear), static_cast<double>(m_fRpm), static_cast<double>(m_fLastRpm));
		}
		else
		{
			m_fShiftFromRpm = m_fLastRpm;
			m_fShiftToRpm = m_fLastRpm - m_pConfig->m_gearDownInitialRPMDrop;
			m_iGearDownState = kShift_Start;
			m_fShiftRpmRange = m_fShiftToRpm - m_fShiftFromRpm;
			m_fShiftRpm = m_fLastRpm;
			m_fShiftFromThrottle = m_fThrottle;
			m_fShiftToThrottle = 0.0f;
			m_fShiftThrottle = m_fThrottle;
			m_fShiftThrottleRange = m_fShiftFromThrottle - 0.0f;
			iSEngAuSim_DebugPrintf("Gear %i to %i Down at RPM:%0.2f lastRPM:%0.2f\n", static_cast<int>(m_fLastGear),
				static_cast<int>(gear), static_cast<double>(m_fRpm), static_cast<double>(m_fLastRpm));
		}
	}

	float t;
	switch (m_iGearUpState)
	{
	case kShift_Start:
		m_iGearUpState = kShift_Change;
		m_fShiftTimer = 0.0f;
		m_fLoad = m_fLoad * 0.5f;
		break;
	case kShift_Change:
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		t = m_fShiftTimer / static_cast<float>(m_pConfig->m_gearUpChangeTime);
		if (!(t > 1.0f))
		{
			m_fShiftRpm = m_fShiftFromRpm - m_fShiftRpmRange * t;
			m_fShiftThrottle = m_fShiftFromThrottle - m_fShiftThrottleRange * t;
		}
		else
		{
			m_iGearUpState = kShift_Pause;
			m_fShiftTimer = 0.0f;
		}
		break;
	case kShift_Pause:
		TriggerEvent(kEvent_GearUp, 0.0f, 0.0f, 0.0f, 0.0f);
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		if (static_cast<float>(m_pConfig->m_gearUpPauseTime) < m_fShiftTimer)
		{
			m_iGearUpState = kShift_Sync;
			m_fShiftTimer = 0.0f;
			m_fShiftFromRpm = m_fShiftRpm;
			m_fShiftToRpm = m_fRpm;
			m_fShiftRpmRange = m_fRpm - m_fShiftRpm;
			m_fShiftFromThrottle = m_fShiftThrottle;
			m_fShiftToThrottle = m_fThrottle;
			m_fShiftThrottleRange = m_fShiftThrottle - m_fThrottle;
		}
		break;
	case kShift_Sync:
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		t = m_fShiftTimer / static_cast<float>(m_pConfig->m_gearSyncTime);
		TriggerEvent(kEvent_BOVStop, 0.0f, 0.0f, 0.0f, 0.0f);
		if (!(t > 1.0f))
		{
			m_fShiftRpm = m_fShiftRpmRange * t + m_fShiftFromRpm;
			m_fShiftThrottle = m_fShiftFromThrottle - m_fShiftThrottleRange * t;
		}
		else
		{
			m_iGearUpState = kShift_Settle;
			m_fShiftTimer = 0.0f;
		}
		break;
	case kShift_Settle:
		m_iGearUpState = kShift_None;
		break;
	}

	switch (m_iGearDownState)
	{
	case kShift_Start:
		m_fShiftTimer = 0.0f;
		m_iGearDownState = kShift_Change;
		m_fLoad = m_fLoad * 0.5f;
		m_fLastGear = m_fGear;
		return;
	case kShift_Change:
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		t = m_fShiftTimer / static_cast<float>(m_pConfig->m_gearDownChangeTime);
		if (t > 1.0f)
		{
			m_fShiftTimer = 0.0f;
			m_iGearDownState = kShift_Pause;
			m_fLastGear = m_fGear;
			return;
		}
		break;
	case kShift_Pause:
		TriggerEvent(kEvent_GearDown, 0.0f, 0.0f, 0.0f, 0.0f);
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		if (static_cast<float>(m_pConfig->m_gearDownPauseTime) < m_fShiftTimer)
		{
			m_fShiftTimer = 0.0f;
			m_fShiftFromRpm = m_fShiftRpm;
			m_fShiftToRpm = m_pConfig->m_gearDownRPMOverthrow + m_fRpm;
			m_iGearDownState = kShift_Sync;
			m_fShiftRpmRange = m_fShiftToRpm - m_fShiftRpm;
			m_fShiftFromThrottle = m_fShiftThrottle;
			m_fShiftToThrottle = 0.5f;
			m_fShiftThrottleRange = m_fShiftThrottle - 0.5f;
		}
		m_fLastGear = m_fGear;
		return;
	case kShift_Sync:
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		t = m_fShiftTimer / static_cast<float>(m_pConfig->m_gearSyncTime);
		if (t > 1.0f)
		{
			m_fShiftTimer = 0.0f;
			m_iGearDownState = kShift_Settle;
			m_fShiftFromRpm = m_fShiftRpm;
			m_fShiftToRpm = m_fRpm;
			m_fShiftRpmRange = m_fRpm - m_fShiftRpm;
			m_fShiftFromThrottle = m_fShiftThrottle;
			m_fShiftToThrottle = m_fThrottle;
			m_fShiftThrottleRange = m_fShiftThrottle - m_fThrottle;
			m_fLastGear = m_fGear;
			return;
		}
		break;
	case kShift_Settle:
		m_fShiftTimer = static_cast<float>(dtMs) + m_fShiftTimer;
		t = m_fShiftTimer / static_cast<float>(m_pConfig->m_gearSyncTime);
		if (t > 1.0f)
		{
			m_iGearDownState = kShift_None;
			m_fLastGear = m_fGear;
			return;
		}
		break;
	default:
		m_fLastGear = m_fGear;
		return;
	}
	m_fShiftRpm = m_fShiftRpmRange * t + m_fShiftFromRpm;
	m_fShiftThrottle = m_fShiftFromThrottle - m_fShiftThrottleRange * t;
	m_fLastGear = m_fGear;
}

// the load follows the throttle (above three quarters) and the revs; a sudden drop from a high
// load opens the blow-off valve
void iSEngAuSim::UpdateLoad(unsigned int dtMs)
{
	const float previous = m_fLoad;
	const float rpm = (m_iGearUpState != kShift_None || m_iGearDownState != kShift_None) ? m_fShiftRpm : m_fRpm;
	const ::iSEngAuSimConfig& config = *m_pConfig;
	float drive = (m_fRevDirection - 0.75f) * 4.0f;
	if (drive < 0.0f)
	{
		drive = 0.0f;
	}
	float load = m_fLoad;
	const float target = drive * (rpm / config.m_rPMMax) * config.m_turboChargerMaxRPM;
	if (load != target)
	{
		const float difference = target - load;
		const float rate = !(difference > 0.0f) ? static_cast<float>(dtMs) * config.m_turboChargerLerpUpPerMs : static_cast<float>(dtMs) * config.m_turboChargerLerpDownPerMs;
		load = difference * rate + load;
	}
	const int state = m_iLoadState;
	m_fLoad = load;
	const float minLoad = g_iSEngAuSim_BOVMinLoad;
	const float change = load - previous;
	switch (state)
	{
	case kLoad_Steady:
		if (g_iSEngAuSim_LoadRiseStep < change)
		{
			m_iLoadState = kLoad_Rising;
			return;
		}
		if (change < g_iSEngAuSim_LoadDropStep)
		{
			m_iLoadState = kLoad_Falling;
			return;
		}
		break;
	case kLoad_Rising:
		if (change < g_iSEngAuSim_LoadDropStep)
		{
			m_iLoadState = kLoad_Falling;
			if (minLoad < previous)
			{
				TriggerEvent(kEvent_BOVStart, 0.0f, 0.0f, 0.0f, 0.0f);
				return;
			}
		}
		break;
	case kLoad_Falling:
		if (g_iSEngAuSim_LoadRiseStep < change)
		{
			m_iLoadState = kLoad_Rising;
			TriggerEvent(kEvent_BOVStop, 0.0f, 0.0f, 0.0f, 0.0f);
			return;
		}
		break;
	}
}

float iSEngAuSim::GetAcceleration(float position, float speed, float drive, float) const
{
	const float rate = m_pConfig->m_gameAccelRate * 1024.0f;
	const float accel = drive / rate;
	const float size = fabsf(position);
	return accel - size / (speed * speed * m_pConfig->m_gameSpeedScale * 1024.0f + 1.0f);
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
	const ::iSEngAuSimConfig::Gear* segment = m_pConfig->m_gears;
	const ::iSEngAuSimConfig::Gear* const current = segment + GetCurveSegment(t);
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

void iSEngAuSim::Update(unsigned int dtMs, float speed, float drive, float unused)
{
	if (m_iGearDownState == kShift_None && m_iGearUpState == kShift_None && m_iStartSeq == 0 && m_iStopSeq == 0)
	{
		// midpoint integration of the engine position over the step
		const float dt = static_cast<float>(dtMs);
		const float half = GetAcceleration(m_fEnginePos, speed, drive, unused) * dt * 0.5f + m_fEnginePos;
		m_fEnginePos = iSEngAuSim_Clamp(GetAcceleration(half, speed, drive, unused) * dt + m_fEnginePos, 0.0f, 1.0f);
		m_fRpm = PositionToRpm(m_fEnginePos);
		m_fRpm = iSEngAuSim_Clamp(m_fRpm, m_pConfig->m_rPMMin, m_pConfig->m_rPMMax);
		m_fThrottle = iSEngAuSim_Clamp(m_fThrottleScale * drive, 0.0f, 1.0f);
	}
	else
	{
		iSEngAuSim_DebugPrintf("No Engine Update: Gear change or start/stop seq in progress\n");
	}
	UpdateStartStop(dtMs);
	UpdateBlat(dtMs);
	UpdateGearChange(dtMs);
	const float rpm = (m_iGearUpState != kShift_None || m_iGearDownState != kShift_None) ? m_fShiftRpm : m_fRpm;
	m_fPitch = (m_pConfig->m_superChargerMaxRPM / m_pConfig->m_rPMMax) * rpm;
	UpdateLoad(dtMs);
	const float change = m_fRpm - m_fLastRpm;
	if (change != 0.0f)
	{
		m_fRevDirectionTarget = !(change < 0.0f) ? 1.0f : 0.0f;
	}
	float direction = m_fRevDirection;
	const float target = m_fRevDirectionTarget;
	if (direction != target)
	{
		direction = (target - direction) * 0.2f + direction;
	}
	m_fRevDirection = direction;
	m_fLastRpm = m_fRpm;
}

#include "SeRTTI.h"
#include "SeApp.h"
#include "SeClockManager.h"
#include "SeManagerBase.h"
#include "SePerformanceTimerTick.h"
#include "SeRttiTemplates.h"
#include "SeTickRate.h"
#include "SlParticle/Common/SlParticle_Platform.h"
#include <math.h>
#include <stdlib.h>

class SeMenu;

SeClockManager* SeClockManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A36C

// Not from the original game: the uncapped frame rate work (SeTickRate.h).
unsigned int SeTickRate::g_rate = SeTickRate::kDefaultRate;
unsigned int SeTickRate::g_fastTick = 0;
unsigned int SeTickRate::g_statFastRecorded = 0;
unsigned int SeTickRate::g_statFastSkipped = 0;
unsigned int SeTickRate::g_statFastSkipFlags = 0;
unsigned int SeTickRate::g_statHeldSlot = 0;
unsigned int SeTickRate::g_statHeldCap = 0;
unsigned int SeTickRate::g_statBuildEstimateUs = 0;
unsigned int SeTickRate::g_renderOnlyFrame = 0;
unsigned int SeTickRate::g_tickLoop = 0;
unsigned int SeTickRate::g_hudPerFrame = 0;
unsigned int SeTickRate::g_inFrameUpdate = 0;
unsigned int SeTickRate::g_statHudFrames = 0;
unsigned int SeTickRate::g_statHudUpdates = 0;
unsigned int SeTickRate::g_statServiceSteps[SeTickRate::kStepServiceCount] = {};
unsigned int SeTickRate::g_statServiceTicks[SeTickRate::kStepServiceCount] = {};
static unsigned int SeTickRate_ReadStepMask()
{
	const char* const text = getenv("SART_STEPMASK");
	return text != 0 && text[0] != 0 ? static_cast<unsigned int>(strtoul(text, 0, 16)) : 0xFFFFFFFFu;
}
unsigned int SeTickRate::g_stepServiceMask = SeTickRate_ReadStepMask();
unsigned int SeTickRate::g_statStuntPresses[2] = {};
unsigned int SeTickRate::g_statStuntStarts[2] = {};
double SeTickRate::g_statStuntLatency[2] = {};
float SeTickRate::g_statStuntLatencyMax[2] = {};
unsigned int SeTickRate::g_statStuntExtra = 0;
int SeTickRate::g_statStuntKeys[3] = { -1, -1, -1 };
float SeTickRate::g_renderDt = 1.0f / static_cast<float>(SeTickRate::kBaseRate);
float SeTickRate::g_alpha = 0.0f;
unsigned int SeTickRate::g_simTick = 0;
unsigned int SeTickRate::g_statBlendSends = 0;
unsigned int SeTickRate::g_statTrackedNodes = 0;
unsigned int SeTickRate::g_statPoseSamples = 0;
unsigned int SeTickRate::g_statPoseBlends = 0;
double SeTickRate::g_statPoseSeconds = 0.0;
unsigned int SeTickRate::g_statSnapNodes = 0;
unsigned int SeTickRate::g_keepHistory = 0;
unsigned int SeTickRate::g_statSnapCameras = 0;
unsigned int SeTickRate::g_statRespots = 0;
char SeTickRate::g_statFeel[1024] = {0};
unsigned int SeTickRate::g_statRace = 0;
unsigned int SeTickRate::g_clockSteps = 0;
float SeTickRate::g_renderBehind = 0.0f;
float SeTickRate::g_renderAhead = 0.0f;
float SeTickRate::g_renderStepBehind = 0.0f;
float SeTickRate::g_frameOffset = 0.0f;
unsigned int SeTickRate::g_frameSerial = 0;
unsigned int SeTickRate::g_statCamSnaps = 0;
unsigned int SeTickRate::g_statCamSnapFlags = 0;
unsigned int SeTickRate::g_statCamCuts = 0;
unsigned int SeTickRate::g_statHudMoved = 0;
unsigned int SeTickRate::g_statHudTurned = 0;
unsigned int SeTickRate::g_statHudScaled = 0;
unsigned int SeTickRate::g_statHudAnimated = 0;
unsigned int SeTickRate::g_statHudCompared = 0;
unsigned int SeTickRate::g_statHudStill = 0;
unsigned int SeTickRate::g_statHudExact = 0;
unsigned int SeTickRate::g_statHudJerkSamples[2] = { 0, 0 };
float SeTickRate::g_statHudJerk[2] = { 0.0f, 0.0f };
unsigned int SeTickRate::g_testMenuPresses = 0;
unsigned int SeTickRate::g_statWaterViews = 0;
unsigned int SeTickRate::g_statWaterShifted = 0;
unsigned int SeTickRate::g_statWaterBodies = 0;
unsigned int SeTickRate::g_slowTickSim = 0;
unsigned int SeTickRate::g_slowUpdates = 0;
unsigned int SeTickRate::g_inSlowUpdate = 0;
unsigned int SeTickRate::g_statColourBlends = 0;
unsigned int SeTickRate::g_statReferenceBlends = 0;
unsigned int SeTickRate::g_statVisibilityBlends = 0;
unsigned int SeTickRate::g_statRacerFrames = 0;
unsigned int SeTickRate::g_statFlareTests = 0;
unsigned int SeTickRate::g_statFlareRead = 0;
unsigned int SeTickRate::g_statFlarePending = 0;
unsigned int SeTickRate::g_statSkidTips = 0;
unsigned int SeTickRate::g_statFillFrames = 0;
unsigned int SeTickRate::g_statLightSetFrames = 0;
unsigned int SeTickRate::g_statScreenFrames = 0;
unsigned int SeTickRate::g_statVehicleFrames = 0;
unsigned int SeTickRate::g_statMapFrames = 0;
unsigned int SeTickRate::g_statCamSpans = 0;

void SeClockManager::Pause()
{
	m_running = 0;
	m_paused = 1;
}

void SeClockManager::Resume()
{
	m_paused = 0;
	m_running = 1;
}

// whole seconds moved out of the fraction (towards zero), leaving it inside (-1, 1)
void SeClockTime::Normalise()
{
	if (m_fraction >= 1.0f)
	{
		const unsigned int whole = static_cast<unsigned int>(floorf(m_fraction));
		m_seconds += whole;
		m_fraction -= static_cast<float>(whole);
	}
	else if (m_fraction <= -1.0f)
	{
		const unsigned int whole = static_cast<unsigned int>(floorf(-m_fraction));
		m_seconds -= whole;
		m_fraction += static_cast<float>(whole);
	}
}

void SeClockManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Core";
}

int SeClockManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 5);
	m_timer.Tick();
	return 1;
}

void SeClockManager::OnClose()
{
	SeManagerBase::OnClose();
	m_history.Clear();
}

int SeClockManager::OnReset()
{
	m_clock = SeClockTime(0, 0.0f);
	m_stepRequested = 0;
	return 1;
}

SeClockManager::SeClockManager()
{
	m_unknownF0 = 0;
	m_updateTicks = 0;
	m_measuredFrameTime = 0.016f;
	m_frameTime = 0.016f;
	m_historyIndex = 0;
	m_time = 0.016f;
	m_stepModeChanged = 0;
	m_prevStepMode = 0;
	m_lockCarry = 0.0f;
	m_stepMode = 0;
	m_minFrameTime = 0.0f;
	m_paused = 0;
	m_running = 0;
	m_timeScale = 1.0f;
	m_invFrameTime = 60.0f;
	m_fixedTimeStepDebugMode = 0;
	m_stepRequested = 0;
	m_maxFrameTime = 0.066f;
	m_historySize = 10;
	m_savedMaxFrameTime = 0.066f;
	m_lock60th = 1;
	m_frameSteps = 0xFFFFFFFF;
	m_noSync = 1;
	m_savedHistorySize = 10;
	m_savedNoSync = 1;
}

SE_RTTI* SeClockManager::GetSE_RTTI() const  // 0x0050BF50
{
	return &SeClockManager::m_SE_RTTI;
}

SE_RTTI* SeClockManager::GetSE_RTTIPtr() const
{
	return &SeClockManager::m_SE_RTTI;
}

SeManagerBase* SeClockManager::GetManager() const  // 0x0050BF60
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeClockManager::GetManagerListVisible()  // 0x0050BF80
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeClockManager::GetMetaFileSerialise() const  // 0x0050BF90
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeClockManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0050BFA0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeClockManager::ResetFrameLength()
{
	m_frameTime = 0.0f;
}

SeClockManager::~SeClockManager()
{
}

void SeClockManager::OnSynchronisedUpdateClock()
{
	if (m_paused != 0)
	{
		SetStepMode(1);
	}
	if (m_running != 0)
	{
		SetStepMode(0);
		m_stepRequested = 0;
	}
	++m_updateTicks;
	m_running = 0;
	m_paused = 0;
	++g_SlFrameCounter;

	float delta = m_timer.Tick();
	m_measuredFrameTime = delta;
	// not in the original: the uncapped loop gives the steps the scheduler counted (SeTickRate::g_clockSteps)
	const unsigned int forcedSteps = SeTickRate::g_clockSteps;
	if (forcedSteps != 0)
	{
		delta = static_cast<float>(forcedSteps) / static_cast<float>(SeTickRate::kBaseRate);
	}
	else if (m_noSync != 0 && delta >= m_maxFrameTime)
	{
		delta = m_maxFrameTime;
	}
	if (m_lock60th != 0)
	{
		delta += m_lockCarry;
		m_lockCarry = 0.0f;
	}
	if (forcedSteps != 0)
	{
		// the scheduler paced the frame: no clamp, no wait
	}
	else if (m_minFrameTime <= 0.0f)
	{
		if (m_noSync != 0 && delta >= m_maxFrameTime)
		{
			delta = m_maxFrameTime;
		}
	}
	else
	{
		while (delta < m_minFrameTime)
		{
			delta += m_timer.Tick();
		}
		if (delta >= m_minFrameTime)
		{
			delta = m_minFrameTime;
		}
	}

	m_stepModeChanged = m_prevStepMode != m_stepMode;
	if (m_stepModeChanged != 0)
	{
		delta = 0.0f;
	}
	m_prevStepMode = m_stepMode;

	if (m_historySize != 0 && forcedSteps == 0)
	{
		if (m_history.GetSize() < m_historySize)
		{
			m_history.Add(delta);
		}
		else
		{
			m_history[m_historyIndex] = delta;
			++m_historyIndex;
			if (m_historyIndex >= m_historySize)
			{
				m_historyIndex = 0;
			}
		}
		const unsigned int count = m_history.GetSize();
		float total = 0.0f;
		for (int i = static_cast<int>(count) - 1; i >= 0; --i)
		{
			total += m_history[i];
		}
		delta = total / static_cast<float>(count);
	}

	m_realFrameTime = m_frameTime;
	m_frameSteps = 0xFFFFFFFF;
	const float frameTime = m_timeScale * delta;
	m_frameTime = frameTime;
	if (m_lock60th != 0)
	{
		// forced: a whole number of steps, kept whole through the float (1/60 * 60 may come out just under 1)
		const int steps = static_cast<int>(floorf(frameTime * 60.0f + (forcedSteps != 0 ? 0.001f : 0.0f)));
		m_frameSteps = steps;
		const float locked = static_cast<float>(steps) / static_cast<float>(SeTickRate::kBaseRate);
		m_lockCarry = frameTime - locked;
		m_frameTime = locked;
		delta = locked / m_timeScale;
	}
	m_time = delta;
	if (m_frameTime > 0.0f)
	{
		m_invFrameTime = 1.0f / m_frameTime;
	}
	if (m_stepMode != 0)
	{
		if (m_stepRequested != 0)
		{
			--m_stepRequested;
		}
		if (m_stepRequested == 0)
		{
			m_frameTime = 0.0f;
		}
	}
	m_clock.m_fraction += m_frameTime;
	do
	{
		m_clock.Normalise();
	} while (m_clock.m_fraction <= -1.0f || m_clock.m_fraction >= 1.0f);
}

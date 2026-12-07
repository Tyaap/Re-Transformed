// Identifiers that are not from the matched symbols are descriptive guesses: Stat_Base::m_enabled, m_flag, m_pParams;
// StatTimer::m_params, m_lastTime, m_running; SeClockManager::ms_pSE_RTTI_SINGLETON and the k* constants.
// Notes:
// - m_params is the stat's own copy of the parameter block (a StatTimer_Params, 0x60 bytes): m_mode (1 always
// accumulate, 2 while running) and m_time (the accumulated time).
#include "SeCore/Common/SeClockManager.h"
#include "StatTimer.h"
#include "Libraries/StatData/Common/Source/StatTimerParams.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kTimerMode_Always = 1,
		kTimerMode_WhileRunning = 2
	};
}

Stat_Base::~Stat_Base()
{
}

StatTimer::StatTimer(Stat_BaseParams* params)
	: m_params(*static_cast<StatTimer_Params*>(params))
{
	m_pParams = &m_params;
	m_lastTime = 0.0f;
	m_running = 0;
}

int StatTimer::Update()
{
	const int mode = m_params.m_mode;
	if ((mode == kTimerMode_WhileRunning && m_running != 0) || mode == kTimerMode_Always)
	{
		const float now = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction +
			static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds);
		m_params.m_time = (now - m_lastTime) + m_params.m_time;
		m_lastTime = now;
	}
	return 0;
}

void StatTimer::Start()
{
	if (m_running == 0)
	{
		m_running = 1;
		m_lastTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction +
			static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds);
	}
}

void StatTimer::Stop()
{
	if (m_running != 0)
	{
		m_running = 0;
		Update();
	}
}

// the destructor body: it only resets the vtable pointers (inlined in its deleting destructor 0x004EC040)
StatTimer::~StatTimer()
{
}

void StatTimer::GetStatSize()
{
	m_params.GetStatSize();
}

void StatTimer::Write(unsigned char*& buffer, unsigned int& size)
{
	m_params.Write(buffer, size);
}

// the hash of the stat's parameters (shared by the stats with the same layout)
unsigned int StatTimer::GetHash()
{
	return m_params.m_hash;
}

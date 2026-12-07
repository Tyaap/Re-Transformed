#include "EngineKillSwitch.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAudio.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_EngineKillSwitch_Step = 0.075f;                                       // 0x00B971CC

// Reset: switched on, no racer, full volume, not killed.
void EngineKillSwitch::Reset()
{
	m_volume = 1.0f;
	m_active = 1;
	m_pRacer = 0;
	m_killed = 0;
}

EngineKillSwitch::EngineKillSwitch()
{
	Reset();
}

EngineKillSwitch::~EngineKillSwitch()
{
}

void EngineKillSwitch::Update(float)
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	m_volume = (m_active != 0) ? m_volume + g_EngineKillSwitch_Step : m_volume - g_EngineKillSwitch_Step;
	const float volume = m_volume < 0.0f ? 0.0f : (m_volume > 1.0f ? 1.0f : m_volume);
	m_volume = volume;
	if (volume == 0.0f)
	{
		if (m_killed == 0)
		{
			static_cast<RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO))->KillSwitch(1);
			m_killed = 1;
		}
	}
	else if (m_killed != 0)
	{
		static_cast<RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO))->KillSwitch(0);
		m_killed = 0;
	}
	static_cast<RacerAudio*>(m_pRacer->m_services.GetService(ServiceHash_RACERAUDIO))->SetVolume(m_volume);
}

#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinearLeastSquares.h"
#include "Racer.h"
#include "RacerNetReplayService.h"
#include "SlMemory/Common/SlMemory.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include "SeCore/Common/SeTickRate.h"

namespace
{
	// seconds taken off the replay clock by Rewind (RaceNetReplay::Rewind takes 10000 ms off its own)
	const double kRewindSeconds = 10.0;

	// the size and alignment passed to the allocator for the network method
	const unsigned int kNetworkMethodSize = 0x250;
	const unsigned int kNetworkMethodAlignment = 16;
}

RacerNetReplayService::RacerNetReplayService()
{
}

void RacerNetReplayService::InitNetworkMethod()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const memory = g_pGlobalAllocator->Alloc(kNetworkMethodSize, kNetworkMethodAlignment, 0, 0);

	if (memory != 0)
	{
		m_pMethod = new (memory) NetworkMethodLinearLeastSquares(m_pRacer, this);
	}
	else
	{
		m_pMethod = 0;
	}
}

void RacerNetReplayService::UpdateServicePostIntegrate(float deltaTime)
{
	// Not in the original: the network clock counts 60 Hz ticks and the packets carry them, so at a fast rate
	// (SeTickRate) this runs once a 60 Hz tick, a tick long (every step at 60 Hz).
	if (!SeTickRate::IsBaseTick())
	{
		return;
	}
	deltaTime *= static_cast<float>(SeTickRate::TicksPerBaseTick());
	NetworkMethodBase* const method = m_pMethod;
	if (method != 0)
	{
		if (g_GameConfig.m_replayMode == EReplayMode_Recording)
		{
			method->UpdateLocal(deltaTime);
		}
		else if (g_GameConfig.m_replayMode == EReplayMode_Playing)
		{
			method->UpdateRemote(deltaTime);
		}
	}
	m_replayTime += deltaTime;
}

void RacerNetReplayService::Rewind()
{
	m_replayTime = static_cast<float>(m_replayTime - kRewindSeconds);
}

float RacerNetReplayService::GetFloatTime()
{
	return m_replayTime;
}

unsigned int RacerNetReplayService::GetUIntTime()
{
	// milliseconds
	return static_cast<unsigned int>(m_replayTime * 1000.0f);
}

RacerNetReplayService::~RacerNetReplayService()
{
}

void RacerNetReplayService::InitialiseService()
{
	RacerNetworkService::InitialiseService();
	m_replayTime = 0.0f;
}

// Identifiers that are not from the matched symbols are
// descriptive guesses: m_replayTime, g_GameConfig, the k* constants and every local.
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinearLeastSquares.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerNetReplayService.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Values of GameConfig::m_replayMode. GameStatePlayGame calls RaceNetReplay::StartRecording for 1 and
	// RaceNetReplay::StartPlaying for 2.

	// seconds taken off the replay clock by Rewind (RaceNetReplay::Rewind takes 10000 ms off its own)
	const double kRewindSeconds = 10.0;

	// Size and alignment passed to the allocator for the network method. The size is larger than
	// the 0x184 the generated NetworkMethodLinearLeastSquares header has recovered, so that header's layout
	// is incomplete; the base class allocates the same 0x250 with alignment 4.
	const unsigned int kNetworkMethodSize = 0x250;
	const unsigned int kNetworkMethodAlignment = 0x10;
}

// the constructor: RacerNetworkService's, then this class's vtable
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

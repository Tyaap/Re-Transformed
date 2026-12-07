#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetPlay.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "RacerNetworkService.h"
#include "ServiceList.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetMatch.h"
#include "Libraries/SumoNet/SumoNet/NetId.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"
#include "SuMTRand.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSizedOutPacket.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kMaxPacketsPerTurn = 2;
}

void RaceNetPlay_OnPacket(int channel, SumoNet::NetInPacket& packet, void* sender, void* context);   // 0x0070ED00

// The host asks every other connected player for their results (packet kind 1).

RaceNetPlay::RaceNetPlay(int a, int b, int localIndex) : SumoNet::NetPlay(a, b)
{
	m_localIndex = static_cast<unsigned char>(localIndex);
	m_turnFlags.m_pair = 0;
	m_networkMethod = kMethod_None;
}

// the play's packet callback taken from the match, then the base reset and
// no turn
void RaceNetPlay::Reset()
{
	SumoNet::NetMatch* const match = m_pMatch;
	match->UnregisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_localIndex);
	SumoNet::NetPlay::Reset();
	m_turnFlags.m_pair = 0;
}

void RaceNetPlay::Update()
{
	SumoNet::NetPlay::Update();
}

void RaceNetPlay::WriteTurnPacket(SumoNet::NetOutPacket& packet)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (match == 0 || !match->IsInitialised() || numRacers <= 0)
	{
		return;
	}
	unsigned int sent = 0;
	unsigned int mask = 0;
	for (int i = 0; i < numRacers; ++i)
	{
		m_nextRacer += 1;
		if (m_nextRacer >= numRacers)
		{
			m_nextRacer = 0;
		}
		Racer* const racer = RaceHandler::GetCar(m_nextRacer);
		if (racer == 0)
		{
			continue;
		}
		RacerNetworkService* const service = static_cast<RacerNetworkService*>(racer->m_services.GetService(ServiceHash_RACERNETWORK));
		if (service != 0 && racer->IsLocallyControlled() &&
			service->PacketReady())
		{
			++sent;
			mask |= 1u << (m_nextRacer);
			if (sent >= kMaxPacketsPerTurn)
			{
				break;
			}
		}
	}
	packet.Write(mask, numRacers);
	for (int i = 0; i < numRacers; ++i)
	{
		if ((mask & (1 << i)) != 0)
		{
			static_cast<RacerNetworkService*>(RaceHandler::GetCar(i)->m_services.GetService(ServiceHash_RACERNETWORK))->WritePacket(packet);
		}
	}
}

void RaceNetPlay::ReadTurnPacket(SumoNet::NetInPacket& packet, int peerIndex)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	const unsigned int numRacers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	if (match == 0 || !match->IsInitialised() || !IsTurnRunning() || numRacers == 0)
	{
		packet.Discard();
		return;
	}
	const unsigned short peerId = *static_cast<const unsigned short*>(GetPreTurnPeer(peerIndex));
	SumoNet::NetMatchPeer* const peer = match->GetPeer(SumoNet::NetId(peerId));
	const unsigned int mask = static_cast<unsigned int>(packet.Read(static_cast<int>(numRacers)));
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if ((mask & (1u << i)) <= 0)   // unsigned
		{
			continue;
		}
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		RacerNetworkService* const service = racer != 0 ? static_cast<RacerNetworkService*>(racer->m_services.GetService(ServiceHash_RACERNETWORK)) : 0;
		if (service == 0)
		{
			packet.Discard();
			return;
		}
		service->ReadPacket(packet, peer, false);
	}
}

void RaceNetPlay::SetRaceTime(int racer, float time)
{
	if (m_raceTimes[racer] < 0.0f)
	{
		m_raceTimes[racer] = time;
	}
}

// every active racer's time has arrived
bool RaceNetPlay::AllResultsReceived()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (m_raceTimes[i] < 0.0f)
		{
			return false;
		}
	}
	return true;
}

// Small accessors and the forwarding overrides.
unsigned char RaceNetPlay::AreResultsSynced() const
{
	return m_turnFlags.m_resultsSynced;
}

void RaceNetPlay::ApplySyncResults()
{
	const float* time = m_raceTimes;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i, ++time)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0)
		{
			RaceHandler::m_ppCar[i]->m_pRacerStats->m_finishTime = *time;
		}
	}
}

unsigned char RaceNetPlay::GetGridPosition(unsigned int racer)
{
	return m_gridPositions[racer];
}

unsigned char RaceNetPlay::IsTurnOutCome() const
{
	return m_turnFlags.m_outcomeKnown;
}

void RaceNetPlay::SetNetworkMethod(int method)
{
	m_networkMethod = method;
}

int RaceNetPlay::GetNetworkMethod() const
{
	return m_networkMethod;
}

// Each of the ten places' finish time: a client sends them to the host (a flag, then the time for a
// racer that counts); the host just keeps the first time it sees for each.
void RaceNetPlay::SendHostMyResults()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised())
	{
		return;
	}
	SumoNet::NetSizedOutPacket<256> packet;
	packet.Write(0, 0, 2);
	RaceNetDebugPrintf("Sending host results...\n");
	for (unsigned int i = 0; i < 10; ++i)
	{
		const Racer* const racer = (RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
		bool counts = false;
		float time = 0.0f;
		if (racer != 0)
		{
			counts = racer->IsLocallyControlled() == 1;
			time = racer->m_pRacerStats->m_finishTime;
		}
		if (match->IsHost())
		{
			if (counts && m_raceTimes[i] < 0.0f)
			{
				m_raceTimes[i] = time;
			}
		}
		else
		{
			packet.WriteBool(counts);
			if (counts)
			{
				packet.WriteBytes(reinterpret_cast<const unsigned char*>(&time), 4);
			}
		}
	}
	if (!match->IsHost())
	{
		match->ReliableSend(match->GetHostPeer()->GetId(), packet, m_localIndex, 0x14, 0, 0);
	}
}

void RaceNetPlay_OnPacket(int, SumoNet::NetInPacket& packet, void*, void* context)
{
	RaceNetPlay* const play = static_cast<RaceNetPlay*>(context);
	SumoNet::NetMatch* const match = play->GetMatch();
	if (match == 0 || !match->IsInitialised() || play->IsTurnRunning() == 0)
	{
		return;
	}
	const int kind = packet.Read(0, 2);
	if (kind == 1)
	{
		play->SendHostMyResults();
		return;
	}
	if (match->IsHost() && kind == 0)
	{
		for (unsigned int i = 0; i < 10; ++i)
		{
			if (packet.ReadBool())
			{
				float time = 0.0f;
				packet.ReadBytes(reinterpret_cast<unsigned char*>(&time), 4);
				play->SetRaceTime(i, time);
			}
		}
		return;
	}
	if (!match->IsHost() && kind == 2)
	{
		float* const times = play->m_raceTimes;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			packet.ReadBytes(reinterpret_cast<unsigned char*>(times + i), 4);
		}
		play->m_turnFlags.m_resultsSynced = 1;
	}
}

void RaceNetPlay::RequestResults()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised() || !match->IsHost())
	{
		return;
	}
	SumoNet::NetSizedOutPacket<256> packet;
	packet.Write(1, 0, 2);
	RaceNetDebugPrintf("Requesting results...\n");
	for (int i = 0; i < GetPreTurnPeerNum(); ++i)
	{
		const SumoNet::NetId* const id = static_cast<const SumoNet::NetId*>(GetPreTurnPeer(i));
		SumoNet::NetMatchPeer* const peer = match->GetPeer(*id);
		if (peer != 0 && peer != match->GetMyPeer() && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing)
		{
			match->ReliableSend(*id, packet, m_localIndex, 0x14, 0, 0);
		}
	}
}

// The host tells every connected peer the race times it has decided on; the results are then synced.
void RaceNetPlay::SendSyncResults()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised() || !match->IsHost())
	{
		return;
	}
	SumoNet::NetSizedOutPacket<256> packet;
	packet.Write(2, 0, 2);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		packet.WriteBytes(reinterpret_cast<const unsigned char*>(&m_raceTimes[i]), 4);
	}
	RaceNetDebugPrintf("Syncing results...\n");
	for (int i = 0; i < GetPreTurnPeerNum(); ++i)
	{
		const SumoNet::NetId* const id = static_cast<const SumoNet::NetId*>(GetPreTurnPeer(i));
		SumoNet::NetMatchPeer* const peer = match->GetPeer(*id);
		if (peer != 0 && peer != match->GetMyPeer() && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing)
		{
			match->ReliableSend(*id, packet, m_localIndex, 0x14, 0, 0);
		}
	}
	m_turnFlags.m_resultsSynced = 1;
}

void RaceNetPlay::ReadTurnOutComePacket(SumoNet::NetInPacket&)
{
}

void RaceNetPlay::WriteTurnOutComePacket(SumoNet::NetOutPacket&) const
{
}

void RaceNetPlay::Init(SumoNet::NetMatch* match)
{
	SumoNet::NetPlay::Init(match);
	if (!match->IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType_Reliable, m_localIndex, true, false))
	{
		match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, m_localIndex, true, false);
	}
	match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_localIndex, RaceNetPlay_OnPacket, this);
	float* time = m_raceTimes;
	for (unsigned int i = 0; i < 10; ++i)
	{
		*time = -1.0f;
		m_gridPositions[i] = static_cast<unsigned char>(i);
		++time;
	}
	m_nextRacer = -1;
	m_turnFlags.m_pair = 0;
}

// The grid: the first places (one per human player) go to the humans in a random order, the rest
// stay in order. The generator is the shared xorshift, seeded from the match options so that every
// peer shuffles alike.
void RaceNetPlay::RandomiseGridPositions()
{
	unsigned int used = 0;
	unsigned int index = 0;
	for (unsigned char position = 0; position < 10; ++position, ++index)
	{
		if (index < static_cast<unsigned int>(Network_GetNumHumanPlayers()))
		{
			const unsigned char remaining = static_cast<unsigned char>(Network_GetNumHumanPlayers() - position);
			unsigned int value = RandNet.genrand_u32();
			char pick = static_cast<char>((value & 0xFF) % remaining);
			for (unsigned char player = 0; static_cast<unsigned int>(player) < static_cast<unsigned int>(Network_GetNumHumanPlayers()); ++player)
			{
				if ((used & (1 << player)) == 0 && pick-- == 0)
				{
					m_gridPositions[player] = position;
					used |= 1 << player;
					break;
				}
			}
		}
		else
		{
			m_gridPositions[index] = position;
		}
	}
}

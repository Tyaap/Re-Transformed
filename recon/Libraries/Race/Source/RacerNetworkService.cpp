#include "BoostService.h"
#include "Racer.h"
#include "RacerNetworkService.h"
#include "StateBase.h"
#include "NetworkMethodBase.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinear.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinearLeastSquares.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinearNew.h"
#include "RaceNetPlay.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "ServiceList.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetworkManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "NetworkLogFileEvent.h"
#include "GenHashTable_ServiceHashes.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

// The service that replicates a racer over the network. It owns the network method, the racer, the time of the latest
// state (milliseconds) and of the last packet sent, and ten quantised control values (0x10 bytes each: minimum,
// maximum, bit count, compressed value) plus the gear. The names of the control slots follow the Racer::HandleInput*
// function each one feeds. The packet: the racer's drive mode (2 bits), the network method's own part, the ten
// quantised controls (each with its own bit count), the gear (3 bits) and the boost level (3 bits, of the boost
// service). Reading stores the drive mode the remote racer is in and clears the time without a packet.

namespace SumoNet { class NetMatchPeer; }

namespace
{
	const float kRemoteTimeout = 0.5f;
	const int kWrongModeDelay = 30;
}

unsigned int RacerNetworkService::GetUIntTime()
{
	return m_time;
}

// The destructor deletes the network method.
RacerNetworkService::~RacerNetworkService()
{
	if (m_pMethod != 0)
	{
		delete m_pMethod;
	}
}

void RacerNetworkService::InitialiseService()
{
	m_noPacketTime = 0.0f;
	m_gear = 0;
	m_time = 0;
	m_physicsFrame = 0;
	m_lastPacketTime = 0;
	m_wrongModeFrames = 0;
	m_remoteDriveMode = eDriveMode_Any;
}

void RacerNetworkService::SetServiceObject(void* racer)
{
	m_pRacer = static_cast<Racer*>(racer);
	InitNetworkMethod();
}

// InitNetworkMethod creates the network method the net play asks for (RaceNetPlay::kMethod_LinearLeastSquares,
// kMethod_Linear or kMethod_LinearNew);
// without a net play there is none.
void RacerNetworkService::InitNetworkMethod()
{
	RaceNetPlay* const play = static_cast<RaceNetPlay*>(RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay);
	if (play == 0)
	{
		return;
	}
	switch (play->GetNetworkMethod())
	{
	case RaceNetPlay::kMethod_LinearLeastSquares:
		#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
		m_pMethod = new NetworkMethodLinearLeastSquares(m_pRacer, this);
		break;
	case RaceNetPlay::kMethod_Linear:
		#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
		m_pMethod = new NetworkMethodLinear(m_pRacer, this);
		break;
	case RaceNetPlay::kMethod_LinearNew:
		#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
		m_pMethod = new NetworkMethodLinearNew(m_pRacer, this);
		break;
	default:
		break;
	}
}

void RacerNetworkService::WritePacket(SumoNet::NetOutPacket& packet)
{
	const int startBits = packet.GetBitSize();  // unused in release builds
	(void)startBits;
	packet.Write(static_cast<unsigned int>(m_pRacer->GetDriveMode(0)), 2);
	m_pMethod->WritePacket(packet);
	packet.Write(m_inputs[0].m_code, m_inputs[0].m_bits);
	packet.Write(m_inputs[1].m_code, m_inputs[1].m_bits);
	packet.Write(m_inputs[2].m_code, m_inputs[2].m_bits);
	packet.Write(m_inputs[3].m_code, m_inputs[3].m_bits);
	packet.Write(m_inputs[4].m_code, m_inputs[4].m_bits);
	packet.Write(m_inputs[5].m_code, m_inputs[5].m_bits);
	packet.Write(m_inputs[6].m_code, m_inputs[6].m_bits);
	packet.Write(m_inputs[7].m_code, m_inputs[7].m_bits);
	packet.Write(m_inputs[8].m_code, m_inputs[8].m_bits);
	packet.Write(m_inputs[9].m_code, m_inputs[9].m_bits);
	packet.Write(static_cast<unsigned int>(m_gear), 3);
	unsigned int boost = 0;
	if (BoostService* const service = static_cast<BoostService*>(m_pRacer->m_services.GetService(ServiceHash_BOOSTSERVICE)))
	{
		boost = service->m_boostLevel;
	}
	packet.Write(boost, 3);
	m_pMethod->GetPacketDataSize();
	m_lastPacketTime = m_time;
}

void RacerNetworkService::ReadPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer* peer, bool replay)
{
	m_noPacketTime = 0.0f;
	m_remoteDriveMode = packet.Read(2);
	m_pMethod->ReadPacket(packet, peer, replay);
	m_inputs[0].m_code = packet.Read(m_inputs[0].m_bits);
	m_inputs[1].m_code = packet.Read(m_inputs[1].m_bits);
	m_inputs[2].m_code = packet.Read(m_inputs[2].m_bits);
	m_inputs[3].m_code = packet.Read(m_inputs[3].m_bits);
	m_inputs[4].m_code = packet.Read(m_inputs[4].m_bits);
	m_inputs[5].m_code = packet.Read(m_inputs[5].m_bits);
	m_inputs[6].m_code = packet.Read(m_inputs[6].m_bits);
	m_inputs[7].m_code = packet.Read(m_inputs[7].m_bits);
	m_inputs[8].m_code = packet.Read(m_inputs[8].m_bits);
	m_inputs[9].m_code = packet.Read(m_inputs[9].m_bits);
	m_gear = packet.Read(3);
	const int boost = packet.Read(3);
	if (BoostService* const service = static_cast<BoostService*>(m_pRacer->m_services.GetService(ServiceHash_BOOSTSERVICE)))
	{
		service->m_boostLevel = boost;
	}
}

// IsValidData asks the network method whether it has valid data
int RacerNetworkService::IsValidData()
{
	if (m_pMethod == 0)
	{
		return 0;
	}
	return m_pMethod->IsValidData();
}

float RacerNetworkService::GetFloatTime()
{
	return static_cast<float>(m_time) / 1000.0f;
}

bool RacerNetworkService::PacketReady()
{
	return m_lastPacketTime < m_time;
}

RacerNetworkService::RacerNetworkService()
{
	m_pMethod = 0;
	m_pRacer = 0;
	m_wrongModeFrames = 0;
	m_remoteDriveMode = eDriveMode_Any;
	m_inputs[0].m_minimum = 0;
	m_inputs[0].m_code = 0;
	m_inputs[0].m_maximum = 1;
	m_inputs[0].m_bits = 2;
	m_inputs[1].m_minimum = 0;
	m_inputs[1].m_code = 0;
	m_inputs[1].m_maximum = 1;
	m_inputs[1].m_bits = 2;
	m_inputs[2].m_bits = 3;
	m_inputs[2].m_code = 0;
	m_inputs[2].m_maximum = 1;
	m_inputs[2].m_minimum = -1;
	m_inputs[3].m_minimum = -1;
	m_inputs[3].m_bits = 3;
	m_inputs[3].m_code = 0;
	m_inputs[3].m_maximum = 1;
	m_inputs[4].m_minimum = 0;
	m_inputs[4].m_code = 0;
	m_inputs[4].m_maximum = 1;
	m_inputs[4].m_bits = 2;
	m_inputs[5].m_minimum = 0;
	m_inputs[5].m_code = 0;
	m_inputs[5].m_maximum = 1;
	m_inputs[5].m_bits = 2;
	m_inputs[6].m_minimum = 0;
	m_inputs[6].m_code = 0;
	m_inputs[6].m_maximum = 1;
	m_inputs[6].m_bits = 2;
	m_inputs[7].m_minimum = 0;
	m_inputs[7].m_code = 0;
	m_inputs[7].m_maximum = 1;
	m_inputs[7].m_bits = 2;
	m_inputs[8].m_minimum = -1;
	m_inputs[8].m_bits = 3;
	m_inputs[8].m_code = 0;
	m_inputs[8].m_maximum = 1;
	m_inputs[9].m_minimum = -1;
	m_inputs[9].m_code = 0;
	m_inputs[9].m_bits = 3;
	m_inputs[9].m_maximum = 1;
}

// while the net play's turn runs the network time advances by one tick plus the physics frames that passed since the
// last call; a remote racer (control 8 / 9) that has not sent a packet for half a second during the race is handed to
// the AI (unless it is respotting, finished or stalled) and given back when packets arrive again; the network method
// updates the racer locally or from the remote data. A remote racer that keeps a drive mode other than the one its
// packets report for 0x1E ticks is forced to transform.
void RacerNetworkService::UpdateServicePostIntegrate(float dt)
{
	// Not in the original: the network clock counts 60 Hz ticks and the packets carry them, so at a fast rate
	// (SeTickRate) this runs once a 60 Hz tick, a tick long (every step at 60 Hz).
	if (!SeTickRate::IsBaseTick())
	{
		return;
	}
	dt *= static_cast<float>(SeTickRate::TicksPerBaseTick());
	SumoNet::NetPlay* const play = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay;
	const unsigned int frame = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_totalStepsSkipped;
	const unsigned int lastFrame = m_physicsFrame;
	bool advanced = false;
	unsigned int passed = 0;
	if (frame > lastFrame)
	{
		passed = frame - lastFrame;
		advanced = true;
		m_physicsFrame = frame;
	}
	if (play != 0 && play->IsTurnRunning())
	{
		if (advanced)
		{
			m_time += passed;
		}
		Racer* const racer = m_pRacer;
		m_time += 1;
		if (racer != 0 && m_pMethod != 0)
		{
			if (racer->IsRemotePlayer())
			{
				const StateBase* const state = racer->m_stateMachine.m_pCurrent;
				const StateID stateId = state != 0 ? state->m_id : StateID_None;
				if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing && stateId != StateID_BehaviourGrid && stateId != StateID_BehaviourRollingStartPlane)
				{
					const float noPacket = m_noPacketTime + dt;
					m_noPacketTime = noPacket;
					if (noPacket > kRemoteTimeout && stateId == StateID_BehaviourRemote)
					{
						RaceNetDebugPrintf("Warning: Switching racer %i to AI...\n", racer->m_index);
						m_pRacer->SwitchToAIControl();
					}
					else if (noPacket < kRemoteTimeout && stateId != StateID_BehaviourRemote)
					{
						RaceNetDebugPrintf("Warning: Switching racer %i back to remote...\n", racer->m_index);
						m_pRacer->SwitchToRemoteControl();
					}
				}
				if (m_noPacketTime < kRemoteTimeout)
				{
					m_pMethod->UpdateRemote(dt);
				}
			}
			else
			{
				m_pMethod->UpdateLocal(dt);
			}
		}
	}
	Racer* const racer = m_pRacer;
	if ((racer->IsRemotePlayer()) && m_noPacketTime < kRemoteTimeout)
	{
		const int driveMode = racer->GetDriveMode(0);
		const int remoteMode = m_remoteDriveMode;
		if (remoteMode == eDriveMode_Any)
		{
			return;
		}
		if (m_wrongModeFrames == 0)
		{
			if (remoteMode != driveMode)
			{
				m_wrongModeFrames = kWrongModeDelay;
			}
			return;
		}
		if (remoteMode != driveMode)
		{
			if (--m_wrongModeFrames != 0)
			{
				return;
			}
			RaceNetDebugPrintf("Incorrect vehicle. Forcing transform.\n");
			switch (m_remoteDriveMode)
			{
			case eDriveMode_Car:
				m_pRacer->GetRacerTransformService()->RequestTransform(RacerTransformService::kTransform_Car);
				return;
			case eDriveMode_Plane:
				m_pRacer->GetRacerTransformService()->RequestTransform(RacerTransformService::kTransform_Plane);
				return;
			case eDriveMode_Boat:
				m_pRacer->GetRacerTransformService()->RequestTransform(RacerTransformService::kTransform_Boat);
				return;
			default:
				return;
			}
		}
	}
	m_wrongModeFrames = 0;
}

void RacerNetworkService::UpdateControls()
{
	m_pRacer->HandleInputAccel(SumoNet::NetFloatDecompress(m_inputs[kControl_Accel].m_bits, m_inputs[kControl_Accel].m_code,
		static_cast<float>(m_inputs[kControl_Accel].m_minimum), static_cast<float>(m_inputs[kControl_Accel].m_maximum)));
	m_pRacer->HandleInputBrake(SumoNet::NetFloatDecompress(m_inputs[kControl_Brake].m_bits, m_inputs[kControl_Brake].m_code,
		static_cast<float>(m_inputs[kControl_Brake].m_minimum), static_cast<float>(m_inputs[kControl_Brake].m_maximum)));
	m_pRacer->HandleInputSteer(SumoNet::NetFloatDecompress(m_inputs[kControl_Steer].m_bits, m_inputs[kControl_Steer].m_code,
		static_cast<float>(m_inputs[kControl_Steer].m_minimum), static_cast<float>(m_inputs[kControl_Steer].m_maximum)), 0);
	m_pRacer->HandleInputPitch(SumoNet::NetFloatDecompress(m_inputs[kControl_Pitch].m_bits, m_inputs[kControl_Pitch].m_code,
		static_cast<float>(m_inputs[kControl_Pitch].m_minimum), static_cast<float>(m_inputs[kControl_Pitch].m_maximum)));
	m_pRacer->HandleInputDrift(SumoNet::NetFloatDecompress(m_inputs[kControl_Drift].m_bits, m_inputs[kControl_Drift].m_code,
		static_cast<float>(m_inputs[kControl_Drift].m_minimum), static_cast<float>(m_inputs[kControl_Drift].m_maximum)));
	m_pRacer->HandleInputReverse(SumoNet::NetFloatDecompress(m_inputs[kControl_Reverse].m_bits, m_inputs[kControl_Reverse].m_code,
		static_cast<float>(m_inputs[kControl_Reverse].m_minimum), static_cast<float>(m_inputs[kControl_Reverse].m_maximum)));
	m_pRacer->HandleInputHandBrake(SumoNet::NetFloatDecompress(m_inputs[kControl_HandBrake].m_bits, m_inputs[kControl_HandBrake].m_code,
		static_cast<float>(m_inputs[kControl_HandBrake].m_minimum), static_cast<float>(m_inputs[kControl_HandBrake].m_maximum)));
	m_pRacer->HandleInputClutch(SumoNet::NetFloatDecompress(m_inputs[kControl_Clutch].m_bits, m_inputs[kControl_Clutch].m_code,
		static_cast<float>(m_inputs[kControl_Clutch].m_minimum), static_cast<float>(m_inputs[kControl_Clutch].m_maximum)));
	m_pRacer->HandleInputGear(m_gear);
	const float stickY = SumoNet::NetFloatDecompress(m_inputs[kControl_StickY].m_bits, m_inputs[kControl_StickY].m_code,
		static_cast<float>(m_inputs[kControl_StickY].m_minimum), static_cast<float>(m_inputs[kControl_StickY].m_maximum));
	const float stickX = SumoNet::NetFloatDecompress(m_inputs[kControl_StickX].m_bits, m_inputs[kControl_StickX].m_code,
		static_cast<float>(m_inputs[kControl_StickX].m_minimum), static_cast<float>(m_inputs[kControl_StickX].m_maximum));
	m_pRacer->HandleInputFlightStick(stickX, stickY);
}

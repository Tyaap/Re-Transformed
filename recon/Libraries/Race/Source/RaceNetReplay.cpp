#include "RaceNetReplay.h"
#include "SeCore/Common/SeDebugRenderManager.h"
#include "GameDatabase.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "RacerNetworkService.h"
#include "ServiceList.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "RaceNetworkManager.h"
#include "RaceNetMessageFactory.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "RacerNetReplayService.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSizedOutPacket.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlFile/Common/SlFileDevice.h"
#include "GenHashTable_ServiceHashes.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <xmmintrin.h>
#include <string.h>

namespace
{
	const unsigned int kRacerDataSize = sizeof(RaceNetReplayFrame().m_racerData[0]);
}

float RaceNetReplay::ms_ReplayTimeScale = 1.0f;  // 0x00B727F4

// Construction, reset, creating and loading a replay.

int RaceNetReplay::ms_ReplayCamCurrentRacer;  // 0x00BD0DC8
int RaceNetReplay::ms_ReplayCamTargetRacer;  // 0x00BD0DCC

float RaceNetReplay::ms_ReplayFov = 45.0f;  // 0x00B728B4

// everything recorded or loaded forgotten (the path and the load buffer stay)
void RaceNetReplay::Reset()
{
	m_replayTime = 0.0f;
	m_mode = RaceNetReplayMode_Stopped;
	m_replayTimeMs = 0;
	m_storeTimer = 0;
	m_numFrames = 0;
	m_frame = 0;
	m_nextMessage = 0;
	memset(m_frames, 0, sizeof(m_frames));
	m_numMessages = 0;
	memset(m_messages, 0, sizeof(m_messages));
	m_fileState = RaceNetReplayFileState_None;
	m_paused = false;
	for (int i = 0; i < 10; ++i)
	{
		m_characters[i] = 0;
	}
	for (int i = 0; i < 10; ++i)
	{
		m_racerWords[i] = 0;
	}
	m_numRacers = 0;
	m_event = 0;
	m_aiMask = 0;
}

// Playing back: each stored frame (0x504 bytes: its time, then 0x80 bytes per racer; the frame count, the next frame)
// up to the replay's time is read into every racer's network service as an incoming packet; the racer count
// is the replay's own.
void RaceNetReplay::ReadRacersData()
{
	for (; m_frame < m_numFrames; ++m_frame)
	{
		const RaceNetReplayFrame& record = m_frames[m_frame];
		if (record.m_time > m_replayTimeMs)
		{
			break;
		}
		for (unsigned int i = 0; i < m_numRacers; ++i)
		{
			const int index = static_cast<int>(i);
			Racer* const racer = RaceHandler::m_ppCar != 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
			RacerNetworkService* const service = static_cast<RacerNetworkService*>(racer->m_services.GetService(ServiceHash_RACENETREPLAY));
			SumoNet::NetInPacket packet(record.m_racerData[i], kRacerDataSize, true);
			service->ReadPacket(packet, 0, false);
			packet.Discard();
		}
	}
}

// Playing back the stored network messages (0x48 bytes each: their time, type, size and data; the
// count and the next one) up to the replay's time: the race network manager's factory makes the message
// of that type, it reads itself from the data and the message manager sends it on (as if it had arrived).
void RaceNetReplay::ReadStoredMessages()
{
	if (m_nextMessage >= m_numMessages)
	{
		return;
	}
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || manager == 0)
	{
		return;
	}
	for (; m_nextMessage < m_numMessages; ++m_nextMessage)
	{
		const RaceNetReplayMessage& stored = m_messages[m_nextMessage];
		if (m_replayTimeMs < stored.m_time)
		{
			break;
		}
		SumoNet::NetInPacket packet(stored.m_data, stored.m_size, true);
		SumoNet::NetMessage* const message = factory->CreateMessage(stored.m_type);
		if (message != 0)
		{
			message->Read(packet);
			manager->SendMessage(message, 0);
		}
	}
}

void RaceNetReplay::InitialiseRecording()
{
	m_numRacers = GameManager::m_GameConfig.m_numCars;
	m_event = GameManager::m_GameConfig.m_pEvent->m_nameHash;
	m_track = GameManager::m_GameConfig.m_pTrack->m_nameHash;

	for (unsigned int i = 0; i < m_numRacers; ++i)
	{
		m_racerWords[i] = GameManager::m_GameConfig.m_teams[i];
		m_characters[i] = GameManager::m_GameConfig.m_pRacerInfo[i]->m_hash;
		const int control = GameManager::m_GameConfig.m_driverTypes[i];
		m_aiMask |= (control == EControlType_AI || control == EControlType_RemoteAI) ? (1u << i) : 0;
	}
}

void RaceNetReplay::StartRecording()
{
	InitialiseRecording();
	m_mode = RaceNetReplayMode_Recording;
}

void RaceNetReplay::StartPlaying()
{
	if (m_fileState == RaceNetReplayFileState_Loaded)
	{
		m_mode = RaceNetReplayMode_Playing;
	}
}

void RaceNetReplay::Stop()
{
	m_mode = RaceNetReplayMode_Stopped;
}

void RaceNetReplay::Pause(bool paused)
{
	m_paused = paused;
}

unsigned char RaceNetReplay::IsPaused()
{
	return m_paused;
}

void RaceNetReplay::Rewind()
{
	if (m_replayTimeMs < 10000)
	{
		return;
	}
	// not in the original: the limits (after the last frame m_frame is one past it)
	if (m_numFrames == 0)
	{
		return;
	}
	if (m_frame >= m_numFrames)
	{
		m_frame = m_numFrames - 1;
	}
	m_replayTimeMs -= 10000;
	while (m_frame > 0 && m_frames[m_frame].m_time > m_replayTimeMs)
	{
		--m_frame;
	}
	const RaceNetReplayFrame& frame = m_frames[m_frame];
	const unsigned int racers = m_numRacers;
	for (unsigned int i = 0; i < racers; ++i)
	{
		const int slot = static_cast<int>(i);
		Racer* const racer = RaceHandler::m_ppCar != 0 && slot < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[slot] : 0;
		RacerNetReplayService* const service = static_cast<RacerNetReplayService*>(racer->m_services.GetService(ServiceHash_RACENETREPLAY));
		service->Rewind();
		SumoNet::NetInPacket packet(frame.m_racerData[i], kRacerDataSize, true);
		service->ReadPacket(packet, 0, true);
	}
}

bool RaceNetReplay::ValidRacersData()
{
	for (unsigned int i = 0; i < m_numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		RacerNetworkService* const service = static_cast<RacerNetworkService*>(racer->m_services.GetService(ServiceHash_RACENETREPLAY));
		if (service->IsValidData() == 0)
		{
			return 0;
		}
	}
	return 1;
}

void RaceNetReplay::SaveReplay()
{
	static unsigned char uVersion = 5;  // 0x00B72950
	static unsigned int uFooter = 0xDEADBEEF;  // 0x00B7294C
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const file = SlFile::OpenBinary(m_path, SlFileHandle::kFlag_Write | SlFileHandle::kFlag_Create, device, 2, &m_fileEvents);
	if (file == 0)
	{
		return;
	}
	file->Write(&uVersion, 1, 0, 0, 0);
	file->Write(&m_numRacers, 4, 0, 0, 0);
	file->Write(&m_event, 4, 0, 0, 0);
	file->Write(&m_track, 4, 0, 0, 0);
	for (unsigned int i = 0; i < m_numRacers; ++i)
	{
		file->Write(&m_racerWords[i], 4, 0, 0, 0);
		file->Write(&m_characters[i], 4, 0, 0, 0);
	}
	file->Write(&m_aiMask, 4, 0, 0, 0);
	file->Write(&m_numFrames, 4, 0, 0, 0);
	for (unsigned int frame = 0; frame < m_numFrames; ++frame)
	{
		file->Write(&m_frames[frame].m_time, 4, 0, 0, 0);
		for (unsigned int racer = 0; racer < m_numRacers; ++racer)
		{
			file->Write(m_frames[frame].m_racerData[racer], kRacerDataSize, 0, 0, 0);
		}
	}
	file->Write(&m_numMessages, 4, 0, 0, 0);
	for (unsigned int i = 0; i < m_numMessages; ++i)
	{
		file->Write(&m_messages[i].m_time, 4, 0, 0, 0);
		file->Write(&m_messages[i].m_type, 1, 0, 0, 0);
		file->Write(&m_messages[i].m_size, 1, 0, 0, 0);
		file->Write(m_messages[i].m_data, m_messages[i].m_size, 0, 0, 0);
	}
	file->Write(&uFooter, 4, 0, 0, 0);
	file->Close(0, 0);
	m_fileState = RaceNetReplayFileState_Saving;
}

namespace
{
	// takes a value out of what is left of a loaded replay; false (not in the original) when that is too little
	bool TakeBytes(const char*& cursor, unsigned int& left, void* out, unsigned int size)
	{
		if (left < size)
		{
			return false;
		}
		memcpy(out, cursor, size);
		cursor += size;
		left -= size;
		return true;
	}

	template <class T>
	bool Take(const char*& cursor, unsigned int& left, T& out)
	{
		return TakeBytes(cursor, left, &out, sizeof(out));
	}
}

// Not in the original, which trusted the file: counts past the arrays, or a file shorter than they say, are refused.
bool RaceNetReplay::ReadLoaded(const char* cursor, unsigned int left)
{
	unsigned int marker;
	unsigned char version;
	if (left < sizeof(marker) + sizeof(version))
	{
		return false;
	}
	left -= sizeof(marker);
	memcpy(&marker, cursor + left, sizeof(marker));
	if (marker != 0xDEADBEEF || !Take(cursor, left, version) || version != 5)
	{
		return false;
	}
	if (!Take(cursor, left, m_numRacers) || m_numRacers > 10 || !Take(cursor, left, m_event) || !Take(cursor, left, m_track))
	{
		return false;
	}
	for (unsigned int i = 0; i < m_numRacers; ++i)
	{
		if (!Take(cursor, left, m_racerWords[i]) || !Take(cursor, left, m_characters[i]))
		{
			return false;
		}
	}
	if (!Take(cursor, left, m_aiMask) || !Take(cursor, left, m_numFrames) || m_numFrames > sizeof(m_frames) / sizeof(m_frames[0]))
	{
		return false;
	}
	for (unsigned int frame = 0; frame < m_numFrames; ++frame)
	{
		if (!Take(cursor, left, m_frames[frame].m_time) ||
			!TakeBytes(cursor, left, m_frames[frame].m_racerData, m_numRacers * kRacerDataSize))
		{
			return false;
		}
	}
	if (!Take(cursor, left, m_numMessages) || m_numMessages > sizeof(m_messages) / sizeof(m_messages[0]))
	{
		return false;
	}
	for (unsigned int i = 0; i < m_numMessages; ++i)
	{
		RaceNetReplayMessage& message = m_messages[i];
		if (!Take(cursor, left, message.m_time) || !Take(cursor, left, message.m_type) || !Take(cursor, left, message.m_size) ||
			message.m_size > sizeof(message.m_data) || !TakeBytes(cursor, left, message.m_data, message.m_size))
		{
			return false;
		}
	}
	return true;
}

void RaceNetReplay::ProcessLoadedFile()
{
	m_fileState = RaceNetReplayFileState_Bad;
	char* const buffer = m_pLoadBuffer;
	if (buffer == 0)
	{
		return;
	}
	if (ReadLoaded(buffer, m_loadSize))
	{
		m_fileState = RaceNetReplayFileState_Loaded;
	}
	else
	{
		m_numRacers = 0;
		m_numFrames = 0;
		m_numMessages = 0;
	}
	m_loadSize = 0;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(buffer, 0);
	m_pLoadBuffer = 0;
}

bool RaceNetReplay::IsLoaded()
{
	return m_fileState == RaceNetReplayFileState_Loaded;
}

bool RaceNetReplay::IsRecording()
{
	return m_mode == RaceNetReplayMode_Recording;
}

// a new replay to record into the file at PATH
void RaceNetReplay::CreateReplay(SlStringT<char> path)
{
	Reset();
	m_path = path;
}

void RaceNetReplay::Render()
{
	if (m_mode != RaceNetReplayMode_Recording)
	{
		return;
	}
	static unsigned int uFlashTime = m_replayTimeMs;
	static bool bShow;
	if (m_replayTimeMs - uFlashTime > 1000)
	{
		bShow = !bShow;
		uFlashTime = m_replayTimeMs;
	}
	if (bShow)
	{
		const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(430.0f, 50.0f, 0.0f, 0.0f);
		SeDebugRenderManager* const debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
		debug->Text2D(position, "- R E C O R D I N G -", SlColourStatic<SlColourRGBA>::RED_AOVR2, 5, -1.0f, -1.0f);
	}
}

// The net replay's destructor: the clock and the physics run at normal speed again, and the replay buffer is freed.
RaceNetReplay::~RaceNetReplay()
{
	SeClockManager::ms_pSE_RTTI_SINGLETON->m_timeScale = 1.0f;
	SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	physics->m_stepScale = 1.0f;
	physics->m_timeScale = 1.0f;
	char* const buffer = m_pLoadBuffer;
	if (buffer != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(buffer, 0);
	}
}

// One more frame of the recording: the time and every racer's network packet (one too long for its
// slot is not stored).
void RaceNetReplay::StoreRacersData()
{
	if (m_numFrames >= 3000)
	{
		return;
	}
	RaceNetReplayFrame& frame = m_frames[m_numFrames];
	frame.m_time = m_replayTimeMs;
	for (unsigned int i = 0; i < m_numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		RacerNetworkService* const service = static_cast<RacerNetworkService*>(racer->m_services.GetService(ServiceHash_RACENETREPLAY));
		SumoNet::NetSizedOutPacket<256> packet;
		service->WritePacket(packet);
		if (packet.GetByteSize() < kRacerDataSize)
		{
			memcpy(frame.m_racerData[i], packet.m_pData, kRacerDataSize);
		}
	}
	++m_numFrames;
}

void RaceNetReplay::StoreMessage(const SumoNet::NetMessage* message)
{
	if (m_mode == RaceNetReplayMode_Recording && m_numMessages < 2048)
	{
		RaceNetReplayMessage& stored = m_messages[m_numMessages];
		SumoNet::NetSizedOutPacket<256> packet;
		message->Write(packet);
		if (packet.GetByteSize() < 64)
		{
			stored.m_time = m_replayTimeMs;
			stored.m_type = message->m_type;
			stored.m_size = static_cast<unsigned char>(packet.GetByteSize());
			memcpy(stored.m_data, packet.m_pData, packet.GetByteSize());
			++m_numMessages;
		}
	}
}

// PATH read whole into a new load buffer (when it exists and nothing is loaded yet); the file
// state becomes Loading and the file events see it through.
void RaceNetReplay::LoadReplay(SlStringT<char> path)
{
	Reset();
	SlFileDevice exists = SlFileDevice_Disk;
	if (SlFile::DoesFileExist(path, exists) && m_pLoadBuffer == 0)
	{
		SlFileDevice device = SlFileDevice_Disk;
		SlFileHandle* const file = SlFile::OpenBinary(path, SlFileHandle::kFlag_Read, device, 2, &m_fileEvents);
		if (file != 0)
		{
			const unsigned int size = file->GetSize();
			m_loadSize = size;
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			m_pLoadBuffer = static_cast<char*>(g_pGlobalAllocator->Alloc(size, 4, 1, 0));
			file->Read(m_pLoadBuffer, m_loadSize, 0, 0, 0);
			file->Close(0, 0);
			m_path = path;
			m_fileState = RaceNetReplayFileState_Loading;
		}
	}
}

void ReplayFileEvent::OnEvent(SlAsyncFileJob* job)
{
	if (job->GetOp() != 2 || job->GetState() != 4)
	{
		return;
	}
	RaceNetReplay* const replay = m_pReplay;
	RaceNetReplayFileState& state = replay->m_fileState;
	switch (state)
	{
	case RaceNetReplayFileState_Loading:
		replay->ProcessLoadedFile();
		break;
	case RaceNetReplayFileState_Saving:
		state = RaceNetReplayFileState_Saved;
		break;
	}
}

// The constructor exposes the replay tweaks (time scale 0..2, the cameras' current and target racer 0..12, the field of view 1..179).
RaceNetReplay::RaceNetReplay()
{
	Reset();
	m_fileEvents.m_pReplay = this;
	m_pLoadBuffer = 0;
	m_loadSize = 0;
	SlXMLAttribute attribute(SlStringT<char>("Replays"));
	SlXML::AccessF32(&attribute, "TimeScale", &RaceNetReplay::ms_ReplayTimeScale, 0, 0.0f, 2.0f, 0.001f);
	SlXML::AccessS32(&attribute, "CurrentRacer", &RaceNetReplay::ms_ReplayCamCurrentRacer, 0, 0, 12);
	SlXML::AccessS32(&attribute, "TargetRacer", &RaceNetReplay::ms_ReplayCamTargetRacer, 0, 0, 12);
	SlXML::AccessF32(&attribute, "FOV", &RaceNetReplay::ms_ReplayFov, 0, 1.0f, 179.0f, 1.0f);
	attribute.ExposeVariabes(SlPhysicsManager::ms_pConnectionListener, 0, 0, 0, 3);
}

void RaceNetReplay::Update(unsigned int ms)
{
	if (m_mode == RaceNetReplayMode_Stopped)
	{
		return;
	}
	const float scale = ms_ReplayTimeScale;
	SeClockManager::ms_pSE_RTTI_SINGLETON->m_timeScale = scale;
	SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	physics->m_stepScale = scale;
	physics->m_timeScale = scale;
	if (m_mode == RaceNetReplayMode_Recording)
	{
		m_storeTimer = m_storeTimer + ms;
		if (100 <= m_storeTimer)
		{
			if (ValidRacersData() != 0)
			{
				StoreRacersData();
			}
			m_storeTimer = 0;
		}
	}
	else if (m_mode == RaceNetReplayMode_Playing)
	{
		ReadRacersData();
		ReadStoredMessages();
	}
	if (!m_paused &&
		(SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode == 0 || SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested == 1))
	{
		const float time = static_cast<float>(ms) * SeClockManager::ms_pSE_RTTI_SINGLETON->m_timeScale + m_replayTime;
		m_replayTime = time;
		m_replayTimeMs = static_cast<unsigned int>(time);
	}
}

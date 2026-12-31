#include "Doppelganger.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SpectreService.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/ZeitgeistFile.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "zlib.h"
#include "Libraries/Race/Source/MessageReceiver.h"
#include "SeCore/Common/SeApp.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "RaceHandler.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlUtils/Common/SlSplineInterpolation.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/NetVecCompress.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <new>
#include <malloc.h>
#include <stdio.h>

// Packing a recording for saving / sending: each sample (position, rotation, 0x20 bytes apart; the sample count plus two) becomes
// 12 bytes (the compressed direction, the compressed rotation and the distance as 16 bits up to 5000), each event (eight bytes: time
// and flags) a word of its flags (low three bits) and its time (29 bits up to 600). The words are zipped behind a 0x28-byte header:
// event and sample counts, zipped and raw sizes, the character's name hash (the racer's record name, or the default name) and the
// two compressed times.

namespace
{
	// a packed mode change: the drive mode in the low 3 bits, the compressed time above
	const unsigned int kEventModeMask = 7;

	const unsigned int kHeaderSize = sizeof(ZeitgeistFileHeader);
}

Spectre::~Spectre()
{
}

// The time attack ghosts of one racer. The service holds six "spectres" (0x4C10 bytes each: the player's own best, four
// staff / friend ghosts and a leaderboard ghost); each has its ghost model (a Doppelganger), the racer it belongs to,
// its playback clock and "playing" flag. The recorder of the current run has its clock and "recording" flag, and the
// racer is kept there. A Zeitgeist (recording) keeps the track distance at its first and latest sample; a lap is valid
// when both are within 30 m of each other.
void SpectreService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
	m_ownSpectre.m_model.m_pOwner = m_pRacer;
	for (int i = 0; i < 4; ++i)
	{
		m_staffSpectres[i].m_model.m_pOwner = m_pRacer;
	}
	m_leaderboardSpectres[0].m_model.m_pOwner = m_pRacer;
}

// The ghost times: the recorded length of a staff ghost (spectres 1-4) or a leaderboard ghost (5).
float SpectreService::GetStaffTime(unsigned int ghost)
{
	return m_staffSpectres[ghost].m_recording.m_length;
}

float SpectreService::GetLeaderboardTime(unsigned int ghost)
{
	return m_leaderboardSpectres[ghost].m_recording.m_length;
}

// the sample for the time (the frame: time times the rate, plus 0.95, truncated; up to 600) keeps the matrix's
// position and orientation as a quaternion (0x20 bytes a frame). A change of drive mode is noted with its time (up to
// eight: time, mode; the count and the last mode kept). The last frame and time are kept.
void Zeitgeist::RecordDirect(const SlSimdMath::SlMatrix4& matrix, int driveMode, float time)
{
	const int frame = static_cast<int>(m_rate * time + 0.95f);
	if (600 <= frame)
	{
		return;
	}
	m_samples[frame].m_position = matrix.row[3];
	{
		float x, y, z, w;
		const float m00 = matrix.row[0].X(), m01 = matrix.row[0].Y(), m02 = matrix.row[0].Z();
		const float m10 = matrix.row[1].X(), m11 = matrix.row[1].Y(), m12 = matrix.row[1].Z();
		const float m20 = matrix.row[2].X(), m21 = matrix.row[2].Y(), m22 = matrix.row[2].Z();
		const float trace = m11 + m00 + m22;
		if (trace > 0.0f)
		{
			const float root = sqrtf(trace + 1.0f);
			const float k = 0.5f / root;
			x = k * (m12 - m21);
			y = (m20 - m02) * k;
			z = (m01 - m10) * k;
			w = 0.5f * root;
		}
		else if (m11 < m00 && m22 < m00)
		{
			const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
			const float k = 0.5f / root;
			x = root * 0.5f;
			y = k * (m10 + m01);
			z = (m02 + m20) * k;
			w = (m12 - m21) * k;
		}
		else if (m11 > m22)
		{
			const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
			const float k = 0.5f / root;
			x = k * (m10 + m01);
			y = root * 0.5f;
			z = (m21 + m12) * k;
			w = (m20 - m02) * k;
		}
		else
		{
			const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
			const float k = 0.5f / root;
			x = k * (m02 + m20);
			y = (m21 + m12) * k;
			z = root * 0.5f;
			w = (m01 - m10) * k;
		}
		SlSimdMath::SlVec(x, y, z, w).Store(m_samples[frame].m_rotation);
	}
	if (driveMode != m_lastDriveMode && m_numModeChanges < 8)
	{
		m_modeChanges[m_numModeChanges].m_driveMode = driveMode;
		m_modeChanges[m_numModeChanges].m_time = time;
		++m_numModeChanges;
		m_lastDriveMode = driveMode;
	}
	m_lastFrame = frame;
	m_length = time;
}

// a recording that ended inside the buffer (1 .. 597 frames) gets two more frames continuing the last step (positions
// 0x20 bytes apart) and two copies of the last orientation; the record's flag clears.
void Zeitgeist::FinishRecord()
{
	const int frame = m_lastFrame;
	if (frame == 0 || frame >= 598)
	{
		return;
	}
	const SlSimdMath::SlVector4& last = m_samples[frame].m_position;
	const SlSimdMath::SlVector4& before = m_samples[frame - 1].m_position;
	const SlSimdMath::SlVec delta = SlSimdMath::SlVec(last) - SlSimdMath::SlVec(before);
	(SlSimdMath::SlVec(last) + delta).Store(m_samples[frame + 1].m_position);
	(SlSimdMath::SlVec(m_samples[m_lastFrame + 1].m_position) + delta).Store(m_samples[m_lastFrame + 2].m_position);
	const SlSimdMath::SlQuaternion& orientation = m_samples[m_lastFrame].m_rotation;
	SlSimdMath::SlQuaternion& copy = m_samples[m_lastFrame + 1].m_rotation;
	copy.m = orientation.m;
	const SlSimdMath::SlQuaternion& again = m_samples[m_lastFrame].m_rotation;
	SlSimdMath::SlQuaternion& copy2 = m_samples[m_lastFrame + 2].m_rotation;
	copy2.m = again.m;
	m_modeChanges[0].m_time = 0.0f;
}

bool Zeitgeist::UnZipBuffer(const void* source, void* dest, unsigned int sourceLength, unsigned int* destLength)
{
	return uncompress(static_cast<Bytef*>(dest), reinterpret_cast<uLongf*>(destLength), static_cast<const Bytef*>(source), sourceLength) == Z_OK;
}

// a saved word is big endian (the console build's order)
void Zeitgeist_SwapEndian(unsigned int* word)
{
	const unsigned int value = *word;
	*word = ((value << 16 | (value & 0xFF00)) << 8) | ((static_cast<int>(value) >> 8) & 0xFF00) | reinterpret_cast<const unsigned char*>(word)[3];
}

// Not in the original: the block's size (0 when it is not known: a staff ghost, from the game's own files), and that the
// samples and events are all there.
bool Zeitgeist::Decompress(void* data, unsigned int size)
{
	const ZeitgeistFileHeader* const header = static_cast<const ZeitgeistFileHeader*>(data);
	const bool bigEndian = header->m_bigEndian != 0;
	int numEvents = header->m_numEvents;
	unsigned int numSamples = static_cast<unsigned int>(header->m_numSamples);
	unsigned int compressedSize = header->m_compressedSize;
	unsigned int rawSize = header->m_rawSize;
	unsigned int packedTime = header->m_packedLength;
	bool loaded = false;
	m_characterHash = header->m_characterHash;
	if (bigEndian)
	{
		Zeitgeist_SwapEndian(&compressedSize);
		Zeitgeist_SwapEndian(&rawSize);
		Zeitgeist_SwapEndian(reinterpret_cast<unsigned int*>(&numEvents));
		Zeitgeist_SwapEndian(&numSamples);
		Zeitgeist_SwapEndian(&packedTime);
	}
	const unsigned int needed = numSamples * sizeof(ZeitgeistPackedSample) + static_cast<unsigned int>(numEvents) * sizeof(unsigned int);
	if (size != 0 && compressedSize > size - sizeof(ZeitgeistFileHeader))
	{
		return false;
	}
	if (!(numEvents <= 8 && numEvents > 0 && rawSize >= needed && numSamples - 4 <= 596 && static_cast<int>(rawSize) >= 0 &&
		static_cast<int>(rawSize) <= static_cast<int>((numEvents + numSamples * 4) * 8)))
	{
		return false;
	}
	m_rate = Race_GameTypeHotLap::m_Frequency;
	m_length = SumoNet::NetFloatDecompress(29, packedTime, 0.0f, 600.0f);
	ZeitgeistPackedSample* const records = static_cast<ZeitgeistPackedSample*>(operator new[](rawSize));
	if (records == 0)
	{
		return false;
	}
	if (UnZipBuffer(header + 1, records, compressedSize, &rawSize) && rawSize >= needed)
	{
		unsigned int* events = static_cast<unsigned int*>(static_cast<void*>(records + numSamples));
		for (unsigned int i = 0; i < numSamples; ++i)
		{
			const ZeitgeistPackedSample& record = records[i];
			int direction = record.m_direction;
			int rotation = record.m_rotation;
			unsigned short length = record.m_length;
			if (bigEndian)
			{
				length = static_cast<unsigned short>((length << 8) | (length >> 8));
				Zeitgeist_SwapEndian(reinterpret_cast<unsigned int*>(&direction));
				Zeitgeist_SwapEndian(reinterpret_cast<unsigned int*>(&rotation));
			}
			const float distance = SumoNet::NetFloatDecompress(16, length, 0.0f, 5000.0f);
			SlSimdMath::SlVector4 position;
			Net3DVectorDecompress(32, direction, position);
			(SlSimdMath::SlVec::Splat(distance) * SlSimdMath::SlVec(position)).Store(position);
			position.W() = 1.0f;
			SlSimdMath::SlQuaternion q;
			NetQuaternionDecompress(29, rotation, q);
			m_samples[i].m_rotation = q;
			m_samples[i].m_position = position;
		}
		for (int i = 0; i < numEvents; ++i)
		{
			unsigned int kind = events[i] & kEventModeMask;
			unsigned int packed = events[i] >> 3;
			if (bigEndian)
			{
				Zeitgeist_SwapEndian(&events[i]);
				packed = events[i] & 0x1FFFFFFF;
				kind = events[i] >> 29;
			}
			m_modeChanges[i].m_time = SumoNet::NetFloatDecompress(29, packed, 0.0f, 600.0f);
			// not in the original: the test (three bits in a file from another player, three models)
			m_modeChanges[i].m_driveMode = kind <= eDriveMode_Boat ? static_cast<int>(kind) : eDriveMode_Car;
		}
		loaded = true;
		m_lastFrame = static_cast<int>(numSamples - 2);
	}
	MemFreeTemp(records);
	return loaded;
}

void SpectreService::ChangeDoppelgangerCharacter(unsigned int characterHash, unsigned int* leaderboardCharacter)
{
	// the player's own ghost keeps its recorded character
	if (m_ownSpectre.m_recording.m_characterHash != 0)
	{
		m_ownSpectre.m_model.Summon(m_ownSpectre.m_recording.m_characterHash);
	}
	for (int i = 0; i < 4; ++i)
	{
		m_staffSpectres[i].m_model.Summon(characterHash);
	}
	if (leaderboardCharacter != 0 && *leaderboardCharacter != 0)
	{
		m_leaderboardSpectres[0].m_model.Summon(*leaderboardCharacter);
	}
}

void SpectreService::UpdateDoppelgangerCharacter()
{
	const unsigned int racerHash = m_pRacer->m_pRacerInfo->m_hash;
	const RacerInfo* const current = m_ownSpectre.m_model.m_pRacer;
	const unsigned int currentHash = current != 0 ? current->m_hash : 0;
	if (racerHash != currentHash)
	{
		m_ownSpectre.m_model.Summon(racerHash);
	}
}

void SpectreService::OnGameStop()
{
	m_ownSpectre.m_model.OnGameStop();
	for (int i = 0; i < 4; ++i)
	{
		m_staffSpectres[i].m_model.OnGameStop();
	}
	m_leaderboardSpectres[0].m_model.OnGameStop();
}

void SpectreService::UpdateService(float)
{
	// the playback and record clocks run on the physics time actually simulated this frame
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	const float stepTime = static_cast<float>(physics->m_stepsSkipped) * physics->m_stepLength;
	if (!(stepTime > 0.0f))
	{
		return;
	}

	if (m_recording != 0)
	{
		m_recordClock += stepTime;
	}
	if (m_ownSpectre.m_playing != 0)
	{
		m_ownSpectre.m_playback += stepTime;
	}
	for (int i = 0; i < 4; ++i)
	{
		if (m_staffSpectres[i].m_playing != 0)
		{
			m_staffSpectres[i].m_playback += stepTime;
		}
	}
	if (m_leaderboardSpectres[0].m_playing != 0)
	{
		m_leaderboardSpectres[0].m_playback += stepTime;
	}
}

void SpectreService::StopRecording()
{
	m_recording = 0;
	m_recorder.FinishRecord();
}

// copies the whole recording: the samples, the mode changes and the summary fields.
void Zeitgeist::CopyFrom(const Zeitgeist& other)
{
	m_pRacer = other.m_pRacer;
	for (int i = 0; i < 600; ++i)
	{
		m_samples[i] = other.m_samples[i];
	}
	for (int i = 0; i < 8; ++i)
	{
		m_modeChanges[i] = other.m_modeChanges[i];
	}
	m_length = other.m_length;
	m_lastFrame = other.m_lastFrame;
	m_rate = other.m_rate;
	m_characterHash = other.m_characterHash;
	m_lastDriveMode = other.m_lastDriveMode;
	m_numModeChanges = other.m_numModeChanges;
	m_firstDistance = other.m_firstDistance;
	m_lastDistance = other.m_lastDistance;
}

// the player's own ghost starts playing from the beginning
void SpectreService::StartPlayback()
{
	m_ownSpectre.Start();
}

// The staff ghosts are spectres 1 .. 4 and the leaderboard ghost spectre 5: starting one (when
// it holds a recording) restarts its clock and its ghost model; ending a staff ghost stops it.
void SpectreService::StartStaffPlayback(int staff)
{
	m_staffSpectres[staff].Start();
}

void SpectreService::EndStaffPlayback(int staff)
{
	m_staffSpectres[staff].Stop();
}

void SpectreService::StartLeaderboardPlayback(int index)
{
	m_leaderboardSpectres[index].Start();
}

void Zeitgeist::Reset()
{
	m_length = 0.0f;
	m_lastFrame = 0;
	for (unsigned int i = 0; i < 600; ++i)
	{
		m_samples[i].m_position = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
		m_samples[i].m_rotation = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);
	}
	for (unsigned int i = 0; i < 8; ++i)
	{
		m_modeChanges[i].m_time = 99999.9f;
		m_modeChanges[i].m_driveMode = eDriveMode_Car;
	}
	m_numModeChanges = 0;
	m_firstDistance = 0.0f;
	m_characterHash = 0;
	m_lastDistance = 0.0f;
	m_lastDriveMode = -1;
}

void Zeitgeist::Record(Racer* racer, float time)
{
	const int driveMode = racer->m_driveMode;
	RecordDirect(racer->GetEntity(eVehicleType_Current)->m_world, driveMode, time);

	// remember where on the track the recording starts and where it is now
	if (time == 0.0f)
	{
		m_firstDistance = racer->m_lineTracker.GetTrackDist();
		return;
	}
	m_lastDistance = racer->m_lineTracker.GetTrackDist();
}

int Zeitgeist::EndRecord()
{
	// a full lap ends where it began (within 30 m, either side of the start line)
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	if (m_firstDistance > trackLength * 0.5f)
	{
		m_firstDistance -= trackLength;
	}
	if (m_lastDistance > trackLength * 0.5f)
	{
		m_lastDistance -= trackLength;
	}
	if (!(fabsf(m_firstDistance - m_lastDistance) < 30.0f))
	{
		return 0;
	}
	return 1;
}

bool Zeitgeist::LoadBuffer(unsigned int track, bool mirror)
{
	if (g_ASNProfile != 0)
	{
		unsigned char* const buffer = static_cast<unsigned char*>(_alloca(12288));
		if (g_ASNProfile->ReadGhostData(track, buffer, 12288, mirror))
		{
			return Decompress(buffer, 12288);
		}
	}
	return false;
}

void Zeitgeist::Playback(float time, SlSimdMath::SlMatrix4* transform, int* split)
{
	using namespace SlSimdMath;
	SlMatrix4& m = *transform;
	m.row[0] = SlVec(cXAxis);
	m.row[1] = SlVec(cYAxis);
	m.row[2] = SlVec(cZAxis);
	m.row[3] = SlVec(cWAxis);
	*split = -1;
	const float position = m_rate * time;
	const int frame = static_cast<int>(position);
	if (m_lastFrame < frame)
	{
		return;
	}
	const float fraction = position - static_cast<float>(frame);
	int before = frame - 1;
	if (before < 0)
	{
		before = 0;
	}
	const int next = frame + 1 < 600 ? frame + 1 : frame;
	const int after = frame + 2 < 600 ? frame + 2 : frame;
	const SlVector4 p1 = m_samples[frame].m_position;
	const SlVector4 p2 = m_samples[next].m_position;
	const SlVector4 p0 = m_samples[before].m_position;
	const SlVector4 p3 = m_samples[after].m_position;
	const SlVector4 t = SimdFloat(fraction);
	SlVector4 point;
	point = SlSplineInterpolation::CatmullRomInterp4(p0, p1, p2, p3, t);

	// the orientation slerped from this frame's to the next's
	const SlVec target = SlVec(m_samples[next].m_rotation);
	SlVec from = SlVec(m_samples[frame].m_rotation);
	float cosine = Dot4(target, from).X();
	if (cosine < 0.0f)
	{
		cosine = -cosine;
		from = SlVec::Zero() - from;
	}
	float fromWeight;
	float toWeight;
	if (static_cast<double>(cosine) < static_cast<double>(kSlerpLimit))
	{
		const float angle = acosf(cosine);
		const float inverse = 1.0f / sinf(angle);
		fromWeight = sinf((1.0f - fraction) * angle) * inverse;
		toWeight = sinf(angle * fraction) * inverse;
	}
	else
	{
		fromWeight = 1.0f - fraction;
		toWeight = fraction;
	}
	SlVector4 blended;
	blended = SlVec::Splat(fromWeight) * from + SlVec::Splat(toWeight) * target;
	QuaternionStoreRows(blended, m);
	m.row[3] = point;
	for (int i = 0; i < 8; ++i)
	{
		if (m_modeChanges[i].m_time <= time)
		{
			*split = m_modeChanges[i].m_driveMode;
		}
	}
}

bool Zeitgeist::Compress(void* out, unsigned int outSize, unsigned int* written)
{
	bool compressed = false;
	const int numEvents = m_numModeChanges;
	if (numEvents == 0 || m_lastFrame == 0)
	{
		return false;
	}
	const int numSamples = m_lastFrame + 2 < 600 ? m_lastFrame + 2 : 600;  // the limit is not in the original (a lap longer than the table)
	const unsigned int rawSize = (numEvents + numSamples * 3) * 4 + kHeaderSize;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	ZeitgeistPackedSample* const raw = static_cast<ZeitgeistPackedSample*>(g_pGlobalAllocator->Alloc(rawSize, 4, 1, 0));
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const zipped = g_pGlobalAllocator->Alloc(rawSize, 4, 1, 0);
	if (raw != 0)
	{
		if (zipped != 0)
		{
			unsigned int* const events = static_cast<unsigned int*>(static_cast<void*>(raw + numSamples));
			ZeitgeistPackedSample* record = raw;
			for (int i = 0; i < numSamples; ++i)
			{
				const SlSimdMath::SlVec position(m_samples[i].m_position);
				const SlSimdMath::SlVec scale = SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::LengthSq3(position)));
				SlSimdMath::SlVector4 direction;
				(scale * position).Store(direction);
				const float length = (SlSimdMath::LengthSq3(position) * scale).X();
				record->m_length = static_cast<unsigned short>(SumoNet::NetFloatCompress(16, length, 0.0f, 5000.0f));
				Net3DVectorCompress(32, direction, record->m_direction);
				NetQuaternionCompress(29, m_samples[i].m_rotation, record->m_rotation);
				++record;
			}
			for (int i = 0; i < numEvents; ++i)
			{
				const ZeitgeistModeChange& event = m_modeChanges[i];
				events[i] = events[i] ^ ((static_cast<unsigned int>(event.m_driveMode) ^ events[i]) & kEventModeMask);
				const unsigned int time = SumoNet::NetFloatCompress(29, event.m_time, 0.0f, 600.0f);
				events[i] = (events[i] & kEventModeMask) | (time * 8);
			}
			unsigned int zippedSize = rawSize;
			if (ZipBuffer(zipped, &zippedSize, raw, rawSize) == 0 && zippedSize < outSize)
			{
				ZeitgeistFileHeader* const header = static_cast<ZeitgeistFileHeader*>(out);
				memcpy(header + 1, zipped, zippedSize);
				header->m_compressedSize = zippedSize;
				header->m_numEvents = numEvents;
				header->m_numSamples = numSamples;
				header->m_rawSize = rawSize;
				const char* name = g_pEmptyString;
				const Racer* const racer = m_pRacer;
				if (racer->m_characterName.m_uLength != 0)
				{
					name = racer->m_characterName.m_pData;
				}
				header->m_characterHash = Hash(name);
				header->m_packedRate = SumoNet::NetFloatCompress(29, m_rate, 0.0f, 600.0f);
				header->m_packedLength = SumoNet::NetFloatCompress(29, m_length, 0.0f, 600.0f);
				header->m_bigEndian = 0;
				*written = zippedSize + kHeaderSize;
				compressed = true;
			}
		}
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(raw, 1);
	}
	if (zipped != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(zipped, 1);
	}
	return compressed;
}

Spectre::Spectre()
{
}

// the run starts recording at the given sample rate, the recorder cleared
void SpectreService::StartRecord(float rate)
{
	m_recordClock = 0.0f;
	m_recording = 1;
	m_recorder.Reset();
	m_recorder.m_rate = rate;
}

// returns whether anything was recorded
int SpectreService::EndRecord()
{
	return m_recorder.EndRecord();
}

void SpectreService::SwapBuffers()
{
	m_ownSpectre.m_recording.CopyFrom(m_recorder);
}

bool SpectreService::LoadPersonalBest(unsigned int track, bool mirror)
{
	m_ownSpectre.m_recording.Reset();
	return m_ownSpectre.m_recording.LoadBuffer(track, mirror);
}

bool SpectreService::LoadStaff(void* data, int index)
{
	if (data == 0)
	{
		return false;
	}
	Zeitgeist& ghost = m_staffSpectres[index].m_recording;
	ghost.Reset();
	return ghost.Decompress(data, 0);
}

bool SpectreService::LoadLeaderboard(void* data, int index)
{
	if (data == 0)
	{
		return false;
	}
	Zeitgeist& ghost = m_leaderboardSpectres[index].m_recording;
	ghost.Reset();
	return ghost.Decompress(data, 12288);  // the block cTimeAttackSelect::SetupGhost makes
}

void Spectre::Update(float time)
{
	Doppelganger* const ghost = &m_model;
	if (m_playing == 0)
	{
		ghost->Hide();
		return;
	}
	const unsigned int first = m_playback == 0.0f;
	SlSimdMath::SlMatrix4 transform;
	int frame;
	m_recording.Playback(m_playback, &transform, &frame);
	ghost->Update(transform, frame, first);
	m_playback = time + m_playback;
	if (m_recording.m_length < m_playback)
	{
		m_playing = 0;
	}
}

// the zip helper: zlib's compress into the buffer
int Zeitgeist::ZipBuffer(void* dest, unsigned int* destLength, const void* source, unsigned int sourceLength)
{
	return compress(static_cast<Bytef*>(dest), reinterpret_cast<uLongf*>(destLength), static_cast<const Bytef*>(source), sourceLength);
}

// SaveBuffer compresses the recording (into a 12 KB buffer on the stack) and, when that worked,
// writes it to the profile as the ghost of the track.
bool Zeitgeist::SaveBuffer(unsigned int track, float time, unsigned int character, bool mirrored)
{
	if (g_ASNProfile == 0)
	{
		return false;
	}
	unsigned int size = 0;
	unsigned char* const buffer = static_cast<unsigned char*>(_alloca(12288));
	if (Compress(buffer, 12288, &size))
	{
		return g_ASNProfile->WriteGhostData(track, time, character, buffer, size, mirrored);
	}
	return false;
}

unsigned int Zeitgeist::ReadCompressedBuffer(void* out)
{
	unsigned int written = 0;
	unsigned char* const buffer = static_cast<unsigned char*>(_alloca(12288));
	if (!Compress(buffer, 12288, &written))
	{
		return 0;
	}
	memcpy(out, buffer, written);
	return written;
}

void SpectreService::WriteDataToDisk(unsigned int, float time)
{
	if (SeApp::ms_pSingleton->FindCommandLineArg("saveghosts") == 0)
	{
		return;
	}
	const unsigned int kBufferSize = 12288;
	unsigned int written = 0;
	unsigned char* const buffer = static_cast<unsigned char*>(_alloca(kBufferSize));
	memset(buffer, 0, kBufferSize);
	if (!m_recorder.Compress(buffer, kBufferSize, &written))
	{
		return;
	}
	const char* character = g_pEmptyString;
	const Racer* const racer = m_pRacer;
	if (racer->m_characterName.m_uLength != 0)
	{
		character = racer->m_characterName.m_pData;
	}
	char name[256];
	sprintf(name, "ghostdata/%s_%s_%.2f.dat", RaceHandler::m_pTrack->m_pInfo->m_pDisplayName, character, static_cast<double>(time));
	const SlStringT<char> path(name);
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const file =
		SlFile::OpenBinary(SlStringT<char>(path.AsChar()), SlFileHandle::kFlag_Write | SlFileHandle::kFlag_Create, device, 2, 0);
	file->Write(buffer, kBufferSize, 0, SlFileHandle::kFlag_Wait, 0);
	file->Close(0, 0);
	file->WaitForJobs();
	SlFile::DeleteHandle(file);
}

SpectreService::SpectreService()
{
}

SpectreService::~SpectreService()
{
	m_pRacer = 0;
}

void SpectreService::Reset()
{
	m_recordClock = 0.0f;
	m_recording = 0;
	m_recorder.Reset();
	m_recorder.m_pRacer = m_pRacer;
	m_ownSpectre.Reset(m_pRacer);
	for (int i = 0; i < 4; ++i)
	{
		m_staffSpectres[i].Reset(m_pRacer);
	}
	m_leaderboardSpectres[0].Reset(m_pRacer);
}

void SpectreService::UpdateServicePostIntegrate(float deltaTime)
{
	if (m_recording != 0)
	{
		m_recorder.Record(m_pRacer, m_recordClock);
		m_recordClock += deltaTime;
	}
	m_ownSpectre.Update(deltaTime);
	for (int i = 0; i < 4; ++i)
	{
		m_staffSpectres[i].Update(deltaTime);
	}
	m_leaderboardSpectres[0].Update(deltaTime);
}

void SpectreService::SavePersonalBest(unsigned int trackHash, float time, unsigned int characterHash, bool mirrored)
{
	m_ownSpectre.m_recording.SaveBuffer(trackHash, time, characterHash, mirrored);
}

// the recording compressed into the buffer; its size
unsigned int SpectreService::ReadCompressedDataBuffer(void* buffer)
{
	return m_ownSpectre.m_recording.ReadCompressedBuffer(buffer);
}

// a ghost back to the start, empty and hidden, recording the racer
void Spectre::Reset(Racer* racer)
{
	m_playback = 0.0f;
	m_playing = 0;
	m_recording.Reset();
	m_recording.m_pRacer = racer;
	m_model.Hide();
}

// a ghost with a recording plays from its start
void Spectre::Start()
{
	if (m_recording.m_lastFrame != 0)
	{
		m_playback = 0.0f;
		m_playing = 1;
		m_model.SetVisibility();
	}
}

// the playback stops where it is.
void Spectre::Stop()
{
	m_playing = 0;
}

void SpectreService::InitialiseService()
{
	SpectreService::Reset();
}

void SpectreService::Render()
{
}

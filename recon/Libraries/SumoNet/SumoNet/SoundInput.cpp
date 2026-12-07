// The voice chat input (the sound input sample of the Wwise SDK, used for VOIP). Captured voice is written into a ring buffer (0x2B110
// bytes: eight seconds of 16 bit mono at 11025 Hz; the write position and its laps, by SumoNetVoice_RingWrite) and the Wwise audio input
// plug-in reads it back (Execute; the read position and its laps). InputOn starts the "Play_VOIP_Input_Source" event (its playing id)
// and registers the input with the manager's four slots, InputOff fades the event out and unregisters it.
// The three InputOn arguments are not used here.
#include "Libraries/SumoNet/SumoNet/SoundInput.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"  // AkAudioFormat, AkAudioBuffer
#include <string.h>

namespace
{
	const unsigned int kRingSize = 0x2B110;
	const int kSlotCount = 4;
}

SoundInput::SoundInput() : m_playingId(0)
{
	m_pRing = new (4u) unsigned char[kRingSize];     // an empty ring buffer
	m_readPos = 0;
	m_readLaps = 0;
	m_writePos = 0;
	m_writeLaps = 0;
	m_idLow = 0xFF;
	m_idHigh = 0;
}

SoundInput::~SoundInput()
{
	InputOff();
}

bool SoundInput::InputOn(unsigned int idLow, unsigned int idHigh, unsigned int idIndex)
{
	m_pRing = new (4u) unsigned char[kRingSize];     // an empty ring buffer
	m_readPos = 0;
	m_readLaps = 0;
	m_writePos = 0;
	m_writeLaps = 0;
	m_idLow = idLow;
	m_idHigh = idHigh;
	m_idIndex = idIndex;
	SeAudio_WwiseManager* const audio = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	const int playingId = audio->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_VOIP_Input_Source"), 0, 0);
	if (playingId != 0)
	{
		m_playingId = playingId;
	}
	SoundInputMgr* const manager = SoundInputMgr::Instance();
	for (int i = 0; i < kSlotCount; ++i)
	{
		if (manager->m_slots[i].m_pInput == 0)
		{
			manager->m_slots[i].m_pInput = this;
			return true;
		}
	}
	return false;
}

bool SoundInput::InputOff()
{
	if (m_playingId != 0)
	{
		SlAudio_Wwise::StopPlayingID(static_cast<unsigned int>(m_playingId), 0);
	}
	m_pRing = new (4u) unsigned char[kRingSize];     // an empty ring buffer
	m_readPos = 0;
	m_readLaps = 0;
	m_writePos = 0;
	m_writeLaps = 0;
	m_idLow = 0xFF;
	m_idHigh = 0;
	SoundInputMgr* const manager = SoundInputMgr::Instance();
	for (int i = 0; i < kSlotCount; ++i)
	{
		if (manager->m_slots[i].m_pInput == this)
		{
			manager->m_slots[i].m_pInput = 0;
			break;
		}
	}
	return true;
}

// 11025 Hz mono (the centre channel), 16-bit integer samples in 2 byte frames, not interleaved
void SoundInput::GetFormatCallback(AkAudioFormat& format)
{
	format.SetAll(11025, AK_SPEAKER_SETUP_MONO, 16, 2, AK_INT, AK_NONINTERLEAVED);
}

// voice data appended to a sound input's ring buffer (in ESI; the size in EAX), wrapping at its end
void SumoNetVoice_RingWrite(SoundInput* stream, const void* data, unsigned int size)
{
	const unsigned int position = stream->m_writePos;
	if (kRingSize < position + size)
	{
		const unsigned int rest = position + size - kRingSize;
		memcpy(stream->m_pRing + position, data, size - rest);
		stream->m_writeLaps += 1;
		stream->m_writePos = rest;
		memcpy(stream->m_pRing, static_cast<const unsigned char*>(data) + (size - rest), rest);
		return;
	}
	memcpy(stream->m_pRing + position, data, size);
	stream->m_writePos += size;
}

// the plug-in's buffer (16-bit mono frames) filled from the
// ring: up to a lap behind the writer, or what the writer has put in this lap
void SoundInput::Execute(void* audioBuffer)
{
	AkAudioBuffer* const buffer = static_cast<AkAudioBuffer*>(audioBuffer);
	unsigned char* const data = static_cast<unsigned char*>(buffer->GetInterleavedData());
	int bytes = buffer->MaxFrames() * 2;
	int given = 0;
	if (static_cast<int>(m_writeLaps) > m_readLaps)
	{
		const int pos = static_cast<int>(m_readPos);
		const int toEnd = static_cast<int>(kRingSize) - pos;
		if (bytes < toEnd)
		{
			memcpy(data, m_pRing + pos, bytes);
			m_readPos = pos + bytes;
			given = bytes;
		}
		else
		{
			unsigned char* const ring = m_pRing;
			memcpy(data, ring + m_readPos, toEnd);
			m_readLaps += 1;
			bytes -= toEnd;
			m_readPos = 0;
			memcpy(data + toEnd, ring, bytes);
			m_readPos = bytes;
			buffer->uValidFrames = static_cast<AkUInt16>((bytes + toEnd) / 2);
			return;
		}
	}
	else
	{
		const int pos = static_cast<int>(m_readPos);
		const int write = static_cast<int>(m_writePos);
		if (pos < write)
		{
			int waiting = write - pos;
			if (waiting >= bytes)
			{
				waiting = bytes;
			}
			memcpy(data, m_pRing + pos, waiting);
			m_readPos = pos + waiting;
			given = waiting;
		}
	}
	buffer->uValidFrames = static_cast<AkUInt16>(given / 2);
}

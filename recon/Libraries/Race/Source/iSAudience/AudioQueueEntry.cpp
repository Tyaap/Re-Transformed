
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "AudioQueueEntry.h"

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"  // AK_EndOfEvent
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <stdio.h>
#include <xmmintrin.h>
#include "Libraries/Race/Source/DialogueArgs.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The audience / announcer queue entries (see iSQueuePriTTL.cpp for the queue). An audio entry is
// a queue entry and a Wwise callback object: its event name (an SlStringT), the game object it plays
// on, whether it is playing and its playing id. New entries wait for ever, play for a day (86400000
// ms) at priority 0x80. Triggering posts the event (the audience game object, WwiseManager, takes at
// most three voices: with more playing on channel 1 nothing is posted) and an entry that could not
// post is dead. Two audio entries match by event name.
// A dialogue entry ("None" as its event name) plays a dialogue event with one argument as a dynamic
// sequence (the sequence's callbacks come to the entry) and keeps a debug text (printed when the
// dialogue does not resolve); dialogue entries match by event and argument, and dying cancels the
// callbacks. A character voice event (two words of the caller's, the line kind, the variant)
// prefixes the argument with a dialogue switch of the game syncs: kind 0 / 1 / 2 -> 0x49 / 0x4B /
// 0x4A; kind 3 -> 0x52 for variant 1, 0x51 for other variants, or no prefix for variant 0.
// Not verified against the running game.

int AudioQueueEntry::Update(unsigned int elapsed)
{
	return iSQueueEntryPriTTL::Update(elapsed) != 0;
}

// any Wwise callback on the entry's event marks the entry dead
void AudioQueueEntry::OnCallBack(unsigned int, int, unsigned int*, float*)
{
	m_dead = 1;
}

void AudioQueueEntry::MarkAsDead()
{
	iSQueueEntryPriTTL::MarkAsDead();
	if (m_playingId != 0xFFFFFFFF)
	{
		SlAudio_Wwise::CancelEventCallBack(m_playingId);
		m_playing = 0;
	}
}

void AudioQueueEntryDialogue::Trigger()
{
	iSQueueEntryPriTTL::Trigger();
	const unsigned int sequence = SlAudio_Wwise::OpenDynamicSequence(m_gameObject, 3, static_cast<SlAudio_WwiseCallBackObject*>(this));
	m_sequence = sequence;
	if (sequence == 0)
	{
		m_dead = 1;
		return;
	}
	const unsigned int node = SlAudio_Wwise::ResolveDialogueEvent(m_event, &m_argument, 1, sequence);
	if (node == 0 && m_pText != 0)
	{
		SlDebugPrintfNoLevel(" Announcer::PlayAnnouncerShout failed to resolve sound: Arguments are ( %s )\n", m_pText);
	}
	SlAudio_Wwise::DynamicPlayListEnqueue(m_sequence, node);
	m_playing = 1;
	SlAudio_Wwise::PlayDynamicSequence(m_sequence);
	SlAudio_Wwise::CloseDynamicSequence(m_sequence);
}

bool AudioQueueEntryDialogue::IsMatch(::iSQueueEntryPriTTL* other)
{
	const AudioQueueEntryDialogue* const dialogue = static_cast<const AudioQueueEntryDialogue*>(other);
	if (other != 0 && dialogue->m_event == m_event
		&& dialogue->m_argument == m_argument)
	{
		return true;
	}
	return false;
}

void AudioQueueEntryDialogue::MarkAsDead()
{
	SlAudio_Wwise::CancelEventCallBack(static_cast<SlAudio_WwiseCallBackObject*>(this));
	m_playing = 0;
	m_dead = 1;
}

void AudioCharacerVoiceEvent::Trigger()
{
	iSQueueEntryPriTTL::Trigger();
	const unsigned int sequence = SlAudio_Wwise::OpenDynamicSequence(m_gameObject, 3, static_cast<SlAudio_WwiseCallBackObject*>(this));
	m_sequence = sequence;
	if (sequence == 0)
	{
		m_dead = 1;
		return;
	}
	unsigned int arguments[2];
	unsigned int* list = arguments;
	unsigned int count = 2;
	switch (m_kind)
	{
	case ::eDriveMode_Car:
		arguments[0] = AudioGameSyncs::GetDialogueArg(DialogueArg_Car_2);
		break;
	case ::eDriveMode_Plane:
		arguments[0] = AudioGameSyncs::GetDialogueArg(DialogueArg_Plane_2);
		break;
	case ::eDriveMode_Boat:
		arguments[0] = AudioGameSyncs::GetDialogueArg(DialogueArg_Boat_2);
		break;
	case ::eDriveMode_Any:
		if (m_variant == 0)
		{
			list = &m_argument;
			count = 1;
		}
		else
		{
			arguments[0] = AudioGameSyncs::GetDialogueArg(m_variant == DialogueArg_Attract ? DialogueArg_Male : DialogueArg_Female);
		}
		break;
	default:
		// the prefix is left uninitialised here
		break;
	}
	arguments[1] = m_argument;
	const unsigned int node = SlAudio_Wwise::ResolveDialogueEvent(m_event, list, count, m_sequence);
	SlAudio_Wwise::DynamicPlayListEnqueue(m_sequence, node);
	m_playing = 1;
	SlAudio_Wwise::PlayDynamicSequence(m_sequence);
	SlAudio_Wwise::CloseDynamicSequence(m_sequence);
}

void AudioQueueEntry::Trigger()
{
	const bool audience = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[1] == m_gameObject;
	if (!audience || SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetNumPlayingOnChannel(1) < 0x3)
	{
		m_playingId = SlAudio_Wwise::PostEvent(m_name.AsChar(), m_gameObject, AK_EndOfEvent, static_cast<SlAudio_WwiseCallBackObject*>(this));
		m_playing = 1;
	}
	iSQueueEntryPriTTL::Trigger();
	if (m_playingId == 0xFFFFFFFF)
	{
		m_dead = 1;
		m_playing = 1;
	}
}

void AudioQueueEntry::DrawDebug(int& x, int& y)
{
	char text[1004];
	if (m_dead != 0)
	{
		sprintf(text, "%s FINISHED", m_name.AsChar());
	}
	else
	{
		sprintf(text, "%s TTL:%i Elap:%i", m_name.AsChar(), static_cast<int>(m_wait), static_cast<int>(m_age));
	}
	const float column = x * 9.0f;
	const float row = y * 10.0f;
	const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(column, row, 0.0f, 0.0f);
	const SlColourRGBA colour(0xFFFFFFFFu);
	SeDebugRenderManager* const debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
	debug->Text2D(position, text, colour, 5, -1.0f, -1.0f);
	++y;
}

SlStringT<char> AudioQueueEntry::GetEventName() const
{
	return m_name;
}

AudioQueueEntry::AudioQueueEntry(SlStringT<char> name, unsigned int gameObject)
{
	m_wait = 0xFFFFFFFF;
	m_age = 0;
	m_delay = 0;
	m_playTime = 86400000;
	m_priority = 0x80;
	m_triggered = 0;
	m_dead = 0;
	m_dropDuplicate = 0;
	m_name = name;
	m_gameObject = gameObject;
	m_playing = 0;
	m_playingId = 0xFFFFFFFF;
}

AudioQueueEntry::~AudioQueueEntry()
{
	if (m_playing != 0 && m_playingId != 0xFFFFFFFF)
	{
		SlAudio_Wwise::CancelEventCallBack(m_playingId);
	}
}

bool AudioQueueEntry::IsMatch(::iSQueueEntryPriTTL* other)
{
	if (other == 0)
	{
		return false;
	}
	if (static_cast<AudioQueueEntry*>(other)->GetEventName() == m_name)
	{
		return true;
	}
	return false;
}

AudioQueueEntryDialogue::AudioQueueEntryDialogue(unsigned int event, unsigned int argument, unsigned int gameObject, const char* text)
	: AudioQueueEntry(SlStringT<char>("None"), gameObject)
{
	m_pText = text;
	m_sequence = 0;
	m_event = event;
	m_argument = argument;
}

AudioQueueEntryDialogue::~AudioQueueEntryDialogue()
{
	if (m_playing != 0)
	{
		SlAudio_Wwise::CancelEventCallBack(static_cast<SlAudio_WwiseCallBackObject*>(this));
		m_playing = 0;
		m_dead = 1;
	}
}

AudioCharacerVoiceEvent::AudioCharacerVoiceEvent(unsigned int event, unsigned int argument, unsigned int gameObject, unsigned int word58,
	unsigned int word5C, int kind, int variant)
	: AudioQueueEntryDialogue(event, argument, gameObject, 0)
{
	m_unknown58 = word58;
	m_variant = static_cast<unsigned int>(variant);
	m_unknown5C = word5C;
	m_kind = kind;
}

AudioCharacerVoiceEvent::~AudioCharacerVoiceEvent()
{
}

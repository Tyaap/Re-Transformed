#include "Audio_DynamicSoundBank.h"
#include "GameDataLoader.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/RacingGame/DynamicGameLoader.inl"
#include "SlCore/Common/SlDebug.h"
#include "VehicleAudioTweaks.h"

void DynamicSoundBank::GatherResources()
{
	const char* const bank = m_pBankName;
	if (bank != 0)
	{
		GameDataLoader::AddDynamicResource(bank, eResourceType_PreparedSoundBank);
	}
}

// the first sound with the event id, or none
DynamicSoundBankSound* DynamicSoundBank::FindSound(unsigned int eventId)
{
	for (unsigned int i = 0; i < m_sounds.m_count; ++i)
	{
		if (m_sounds.m_pData[i].m_eventId == eventId)
		{
			return &m_sounds.m_pData[i];
		}
	}
	return 0;
}

// the sound's event prepared when it is not loaded. Its state is set first (the original set it after the call): Wwise's
// bank thread can call back before the call returns, and a callback that finds the old state is ignored.
void DynamicSoundBank::LoadSound(unsigned int eventId)
{
	DynamicSoundBankSound* const sound = FindSound(eventId);
	if (sound != 0 && sound->m_state == DynamicSoundBankSoundState_NotLoaded)
	{
		sound->m_state = DynamicSoundBankSoundState_Loading;
		SlAudio_Wwise::PrepareEvents(&sound->m_eventId, 1, this);
	}
}

// A new bank has no sounds and no bank file.
DynamicSoundBank::DynamicSoundBank() : m_pBankName(0)
{
}

// Every sound of the bank that is not loaded has its event prepared (the first entry with its id) and
// becomes loading.
void DynamicSoundBank::LoadAllSounds()
{
	for (unsigned int i = 0; i < m_sounds.m_count; ++i)
	{
		LoadSound(m_sounds[i].m_eventId);
	}
}

void DynamicSoundBank::UnloadAllSounds()
{
	for (unsigned int i = 0; i < m_sounds.m_count; ++i)
	{
		UnloadSound(m_sounds[i].m_eventId);
	}
}

// a bank load / unload finished (callback type 1): the sound with the id moves from loading to
// loaded or from unloading to not loaded
void DynamicSoundBank::OnCallBack(unsigned int bankId, int type, unsigned int*, float*)
{
	DynamicSoundBankSound* const sound = FindSound(bankId);
	if (type == 1 && sound != 0)
	{
		if (sound->m_state == DynamicSoundBankSoundState_Loading)
		{
			SlDebugPrintfNoLevel(" DynamicSoundBank: %s loaded\n", sound->m_pName);
			sound->m_state = DynamicSoundBankSoundState_Loaded;
		}
		else if (sound->m_state == DynamicSoundBankSoundState_Unloading)
		{
			SlDebugPrintfNoLevel(" DynamicSoundBank: %s Unloaded\n", sound->m_pName);
			sound->m_state = DynamicSoundBankSoundState_NotLoaded;
		}
	}
}

// the sound with the event id, when it is loaded, becomes unloading (first, as in LoadSound) and has its event
// unprepared (the bank is the callback)
void DynamicSoundBank::UnloadSound(unsigned int eventId)
{
	DynamicSoundBankSound* const sound = FindSound(eventId);
	if (sound != 0 && sound->m_state == DynamicSoundBankSoundState_Loaded)
	{
		sound->m_state = DynamicSoundBankSoundState_Unloading;
		SlAudio_Wwise::UnPrepareEvents(&sound->m_eventId, 1, this);
	}
}

// A bank going away unprepares its loaded sounds, stops being the callback of bank loads (which waits for a callback that is
// running) and drops the sounds. The original dropped them first, under a callback still using them.
DynamicSoundBank::~DynamicSoundBank()
{
	UnloadAllSounds();
	SlAudio_Wwise::CancelBankCallBack(this);
	m_sounds.Clear();
}

// a sound (a Wwise event by name) joins the bank, not loaded
void DynamicSoundBank::AddSound(const char* name)
{
	DynamicSoundBankSound sound;
	sound.m_eventId = SlAudio_Wwise::GetIDFromString(name);
	sound.m_pName = name;
	sound.m_state = DynamicSoundBankSoundState_NotLoaded;
	m_sounds.Add(sound);
}

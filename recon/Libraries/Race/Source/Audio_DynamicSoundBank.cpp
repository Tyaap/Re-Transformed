#include "Libraries/Race/Source/Audio_DynamicSoundBank.h"
#include "GameDataLoader.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/RacingGame/DynamicGameLoader.inl"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void DynamicSoundBank::GatherResources()
{
	const char* const bank = m_pBankName;
	if (bank != 0)
	{
		GameDataLoader::AddDynamicResource(bank, ::eResourceType_PreparedSoundBank);
	}
}

// the first sound with the event id, or none (no PC copy: in line in LoadAllSounds, UnloadAllSounds and OnCallBack)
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

// the sound's event prepared when it is not loaded (no PC copy: in line in LoadAllSounds)
void DynamicSoundBank::LoadSound(unsigned int eventId)
{
	DynamicSoundBankSound* const sound = FindSound(eventId);
	if (sound != 0 && sound->m_state == DynamicSoundBankSoundState_NotLoaded)
	{
		SlAudio_Wwise::PrepareEvents(&sound->m_eventId, 1, static_cast<SlAudio_WwiseCallBackObject*>(this));
		sound->m_state = DynamicSoundBankSoundState_Loading;
	}
}

// A new bank (a pending loader) has no sounds and no bank file; a bank going away unprepares its
// loaded sounds, drops them and stops being the callback of bank loads.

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

// Every sound of the bank that is loaded has its event unprepared (the first entry with that id;
// the bank is the callback) and becomes unloading.
// the sound's event unprepared when it is loaded (no PC copy: in line in UnloadAllSounds)
void DynamicSoundBank::UnloadSound(unsigned int eventId)
{
	DynamicSoundBankSound* const sound = FindSound(eventId);
	if (sound != 0 && sound->m_state == DynamicSoundBankSoundState_Loaded)
	{
		SlAudio_Wwise::UnPrepareEvents(&sound->m_eventId, 1, static_cast<SlAudio_WwiseCallBackObject*>(this));
		sound->m_state = DynamicSoundBankSoundState_Unloading;
	}
}

DynamicSoundBank::~DynamicSoundBank()
{
	UnloadAllSounds();
	m_sounds.Clear();
	SlAudio_Wwise::CancelBankCallBack(this);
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

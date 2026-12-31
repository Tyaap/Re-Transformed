
#include "Racer.h"
#include "AudioGameSyncs.h"
#include "VehicleAudioInfo.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ServiceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "World.h"
#include "RacerAllStarPower.h"
#include "GameConfig.h"
#include "Audio_AllStarMusic.h"
#include "Audio_DynamicSoundBank.h"
#include "GameDatabase.h"
#include "SlCore/Common/SlStringT.h"
#include "Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "GenHashTable_ServiceHashes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "VehicleAudioTweaks.h"
#include <float.h>
#include <math.h>

namespace
{
	// Guessed: the names (the step comment above Update). The All Star music step, in m_musicFlag.
	enum
	{
		kMusicStep_Choose = 0,
		kMusicStep_Setup = 1,
		kMusicStep_Start = 2
	};
}

float g_AudioAllStarMusic_DefaultTakeOverDistance = 500.0f;  // 0x00AB43D0

// a bank that belongs to no racer and is not loaded
AllStarBankSetup::AllStarBankSetup()
{
	m_pRacerInfo = 0;
	m_loaded = 0;
}

void AudioAllStarMusic::Reset()
{
	m_pMusicRacer = 0;
	m_musicFlag = kMusicStep_Choose;
}

Racer* AudioAllStarMusic::GetLeadingLocal()
{
	Racer* leading = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		if (RaceHandler::IsLeadingLocal(racer))
		{
			leading = racer;
		}
	}
	return leading;
}

AllStarBankSetup::~AllStarBankSetup()
{
}

// the ten banks unloaded and marked unloaded
void AllStarSoundBanks::Reset()
{
	for (int i = 0; i < 10; ++i)
	{
		m_banks[i].m_bank.UnloadAllSounds();
		m_banks[i].m_loaded = 0;
	}
}

// For each active racer whose car has racer info: its bank (the one at the racer's index) is
// loaded while the car's AllStar status is active and unloaded when it is not, if the bank belongs
// to the car's racer info. The check runs ten times per racer, always on the same bank.
void AllStarSoundBanks::Update()
{
	if (m_enabled == 0)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const car = (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
			? RaceHandler::m_ppCar[i] : 0;
		if (car == 0 || car->m_pRacerInfo == 0)
		{
			continue;
		}
		for (int pass = 0; pass < 10; ++pass)
		{
			AllStarBankSetup& bank = m_banks[i];
			if (bank.m_pRacerInfo == RaceHandler::GetCar(i)->m_pRacerInfo)
			{
				const int loaded = RaceHandler::GetCar(i)->m_statusController.m_activeStatusMask & status_AllStar;
				if (loaded != bank.m_loaded)
				{
					if (loaded != 0)
					{
						bank.m_bank.LoadAllSounds();
					}
					else
					{
						bank.m_bank.UnloadAllSounds();
					}
					bank.m_loaded = loaded;
				}
			}
		}
	}
}

// no music racer yet, the default take-over distance (500)
AudioAllStarMusic::AudioAllStarMusic()
{
	m_takeOverDistance = g_AudioAllStarMusic_DefaultTakeOverDistance;
	m_pMusicRacer = 0;
	m_musicFlag = kMusicStep_Choose;
}

void AudioAllStarMusic::RequestStop(Racer* racer)
{
	const int music = RaceHandler::m_pWorld->m_pAudioManager->m_musicState;
	if (music == AudioState_Intro || music == AudioState_Outro || racer != m_pMusicRacer)
	{
		return;
	}
	m_pMusicRacer = 0;
	const Racer* const leading = GetLeadingLocal();
	if (leading == 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Car);
		m_musicFlag = kMusicStep_Choose;
		return;
	}
	switch (GameManager::m_GameConfig.m_pTrack->m_musicKind)
	{
	case TrackInfo::kMusicType_BasicLoop:
		RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Basic_Looping);
		break;
	case TrackInfo::kMusicType_DriveMode:
	{
		const unsigned int none = static_cast<unsigned int>(SlAudio_Wwise::GetIDFromString("None"));
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_AllStarMusic_Character), none);
		switch (leading->m_driveMode)
		{
		case eDriveMode_Plane:
			RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Plane);
			break;
		case eDriveMode_Boat:
			RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Boat);
			break;
		default:
			RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Car);
			break;
		}
		break;
	}
	case TrackInfo::kMusicType_PerLap:
	{
		const unsigned int lap = static_cast<unsigned int>(leading->m_lap);
		if (lap < static_cast<unsigned int>(GameManager::m_GameConfig.m_pTrack->m_numLapStates))
		{
			const unsigned int state = static_cast<unsigned int>(GameManager::m_GameConfig.m_pTrack->m_lapStates[lap]);
			if (static_cast<unsigned int>(RaceHandler::m_pWorld->m_pAudioManager->m_musicState) != state)
			{
				RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(static_cast<AudioStates>(state));
			}
		}
		break;
	}
	}
	m_musicFlag = kMusicStep_Choose;
}

int __stdcall AudioAllStarMusic::CanPlay(Racer* racer)
{
	if (racer == 0)
	{
		return 0;
	}
	const AllStar::RacerAllStarPower* const allStar =
		static_cast<const AllStar::RacerAllStarPower*>(racer->m_services.GetService(ServiceHash_ALLSTARPOWER));
	const float left = allStar->m_duration - allStar->m_runTime;
	if (!(left < 3.0f) || allStar->m_duration == -1.0f)
	{
		const int music = RaceHandler::m_pWorld->m_pAudioManager->m_musicState;
		if (music != AudioState_Intro && music != AudioState_Outro)
		{
			return 1;
		}
	}
	return 0;
}

AllStarSoundBanks::~AllStarSoundBanks()
{
	m_enabled = 0;
	Reset();
}

void AudioAllStarMusic::SetNewMusicMaster(Racer* racer)
{
	if (racer != m_pMusicRacer)
	{
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			SlStringT<char> name(racer->m_characterName);
			name += "_AllStar";
			Announcer::PlayAnnouncerShout(Hash(name.AsChar()), 1, 0, 2000);
		}
		m_pMusicRacer = racer;
		m_musicFlag = kMusicStep_Setup;
	}
}

void AudioAllStarMusic::RequestStart(Racer* racer)
{
	if (CanPlay(racer) == 0 || racer == 0)
	{
		return;
	}
	if (m_pMusicRacer == 0)
	{
		if (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI ||
			racer->m_control == EControlType_Remote)
		{
			float nearest = FLT_MAX;
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const other = RaceHandler::GetCar(i);
				if (other != 0 && other != racer && !(other->m_control == EControlType_AI || other->m_control == EControlType_RemoteAI ||
			other->m_control == EControlType_Remote))
				{
					const float distance = SlAbs(RaceHandler::GetDistanceBetweenRacers(racer->m_index, other->m_index));
					if (distance < nearest)
					{
						nearest = distance;
					}
				}
			}
			if (m_takeOverDistance <= nearest)
			{
				return;
			}
		}
	}
	else if (!RaceHandler::IsLeadingLocal(racer) && !(racer->IsHumanControlled() && !m_pMusicRacer->IsHumanControlled()))
	{
		if (racer->IsHumanControlled() && m_pMusicRacer->IsHumanControlled())
		{
			if (RaceHandler::GetCurrentPosition(m_pMusicRacer->m_index) <= RaceHandler::GetCurrentPosition(racer->m_index))
			{
				return;
			}
		}
		else
		{
			const Racer* const leading = GetLeadingLocal();
			// not in the original: with no local racer to measure from, the music stays with its racer
			if (leading == 0)
			{
				return;
			}
			const float current = SlAbs(RaceHandler::GetDistanceBetweenRacers(m_pMusicRacer->m_index, leading->m_index));
			const float candidate = SlAbs(RaceHandler::GetDistanceBetweenRacers(racer->m_index, leading->m_index));
			if (current <= candidate)
			{
				return;
			}
		}
	}
	SetNewMusicMaster(racer);
}

// The steps of the All Star music: choosing the racer nearest the leading local player, setting
// the music up for that racer's vehicle, then starting it (a network racer's joins at how far
// its power has run).
void AudioAllStarMusic::Update()
{
	switch (m_musicFlag)
	{
	case kMusicStep_Choose:
	{
		Racer* const leader = GetLeadingLocal();
		if (leader == 0)
		{
			return;
		}
		if (m_pMusicRacer != 0)
		{
			return;
		}
		Racer* nearest = 0;
		float best = FLT_MAX;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const other = RaceHandler::GetCar(i);
			if ((other->m_statusController.m_activeStatusMask & status_AllStar) != 0)
			{
				float distance = RaceHandler::GetDistanceBetweenRacers(leader->m_index, other->m_index);
				distance = distance > 0.0f ? distance : -distance;
				if (distance < best)
				{
					nearest = other;
					best = distance;
				}
			}
		}
		if (nearest != 0)
		{
			RequestStart(nearest);
		}
	}
	break;
	case kMusicStep_Setup:
	{
		const VehicleAudioInfo* const audio = GameDatabase::GetVehicleAudio(m_pMusicRacer->m_pRacerInfo->m_hash);
		if (audio == 0)
		{
			m_musicFlag = kMusicStep_Choose;
			return;
		}
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_AllStarMusic_Character), audio->m_musicId);
		m_musicFlag = kMusicStep_Start;
		if (RaceHandler::m_pWorld->m_pAudioManager->m_musicState == AudioState_ALLSTAR)
		{
			RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Car);
		}
	}
	break;
	case kMusicStep_Start:
	{
		RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_ALLSTAR);
		const TrackInfo* const track = GameManager::m_GameConfig.m_pTrack;
		const OutputRouting routing = RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None, 19);
		int seek = 0;
		if (m_pMusicRacer->m_control == EControlType_AI || m_pMusicRacer->m_control == EControlType_RemoteAI ||
			m_pMusicRacer->m_control == EControlType_Remote)
		{
			const AllStar::RacerAllStarPower* const power =
				static_cast<const AllStar::RacerAllStarPower*>(m_pMusicRacer->m_services.GetService(ServiceHash_ALLSTARPOWER));
			if (power != 0)
			{
				seek = static_cast<int>(power->m_runTime / 1000.0f);
			}
		}
		SlAudio_Wwise::SeekOnEvent(SlAudio_Wwise::GetIDFromString(track->m_pMusic), routing, seek, false);
		m_musicFlag = kMusicStep_Choose;
	}
	break;
	}
}

// Every racer of the race with an all star weapon audio record gets the bank at its index: the
// record's sound bank file and its twenty events (those that are set and not "(unknown)").
AllStarSoundBanks::AllStarSoundBanks()
{
	m_enabled = 1;
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		RacerInfo* const racer = GameManager::m_GameConfig.m_pRacerInfo[i];
		if (racer == 0)
		{
			continue;
		}
		const AllStarWeaponAudioInfo* const audio = GameDatabase::GetAllStarWeaponAudio(racer->m_hash);
		if (audio == 0)
		{
			continue;
		}
		AllStarBankSetup& bank = m_banks[i];
		bank.m_bank.m_pBankName = audio->m_soundBank;
		bank.m_loaded = 0;
		bank.m_pRacerInfo = racer;
		const SlStringT<char> unknown("(unknown)");
		for (int j = 0; j < 20; ++j)
		{
			if (!(unknown == audio->m_events[j]) && *audio->m_events[j] != 0)
			{
				bank.m_bank.AddSound(audio->m_events[j]);
			}
		}
	}
}

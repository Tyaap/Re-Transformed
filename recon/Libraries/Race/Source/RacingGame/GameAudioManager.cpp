#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "AudioSwooshHashes.h"
#include "Libraries/Race/Source/Audio_AllStarMusic.h"

#include "Libraries/Race/Source/AudioDistanceBaseMixing.h"
#include "Libraries/Race/Source/AudioFixedPoolItem.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "Libraries/Race/Source/Audio_Occlusion.h"

#include "Libraries/Race/Source/DopplerCalcuator.h"
#include "Libraries/Race/Source/DrawEventsOnScreen.h"
#include "Libraries/Race/Source/EngineKillSwitch.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameMusicCB.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerAnimParams.h"
#include "Libraries/Race/Source/RacerAudio.h"

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"

#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/RacingGame/WaterAmbience.h"

#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/Wwise_ControlEvent.h"
#include "Libraries/Race/Source/iSAudience/iSQueuePriTTL.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"

#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"  // AK::SoundEngine::StopPlayingID
#include "GameStringHashes.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SpeakerVolumes.h"
#include "Libraries/Race/Source/GameManager.h"
#include <stdlib.h>
#include "Libraries/Race/Source/World.h"
#include "CameraManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/GameDataLoader.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlResourceCollision.h"
#include "SlPhysics/Common/Shared/SlResourceMesh.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include <stdio.h>
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/MotionFXRumble.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/iSAudience/AudioQueueEntry.h"

#include <new>

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SeRender/Common/SeCamera.h"

#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SlModel/Common/SlModel.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SlInput/Common/SlGamepad.h"
#include <string.h>
#include "DynamicGameLoader.inl"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/RacingGame/WaterSplashAudio.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The race's audio front: music state and its timer, the four ambience loops, the distance mixer, the all
// star music, twelve priority queues of crowd / announcer events (0x18 bytes each) and the restart state.
// The g_* names of the two tuning values are descriptive. The liquid kinds in GetLiquidSwitch are hashes of
// the track's liquid name (strings not known).

// The kill switches, occlusion and the debug event list. Members: the ten engine kill switches (0x10 bytes
// each: an active flag, the racer), the on-screen event list and its switch, the occlusion manager and occlusion on.
// A racer whose kind is 7 or 9 gets no kill switches.
namespace
{
	const int kNumKillSwitches = 10;

	const int kPoolSteps = 32;

	typedef SePtr<SeAudio_Wwise_ParamControl_InstanceNode > SoundPtr;

	const unsigned int kEventSize = 0x14;
	const unsigned int kAllStarEventsBase = 0xEB;

	const unsigned int kSurfaceCount = 0x16;
	const unsigned int kLastSurface = kSurfaceCount - 1; // guessed name

	const unsigned int kAudioOptionsObject = 0xBABB1E;

	const int kWeaponEvents = 20;
	const int kWeaponEventIds = 0x3AC;              // 47 weapons
	const int kAllStarWeapon1 = ::kWPN_ROCKET_ALLSTAR * kWeaponEvents;
	const int kAllStarWeapon2 = ::kWPN_MINE_ALLSTAR * kWeaponEvents;
	const int kAllStarWeapon3 = ::kWPN_BLAST_ALLSTAR * kWeaponEvents;

	struct RacerDistance
	{
		float m_squared;
		int m_racer;
	};

	// kept: the animation callback, its address passed to Add / RemoveAnimationCallback
	void RacerAnimationCallback(void* owner, GenHashTable_AnimationHashes state, GenHashTable_AnimationHashes event, unsigned int starting)  // 0x006F5210
	{
		RaceHandler::m_pWorld->m_pAudioManager->AnimationCallback(static_cast<RacerAnimParams*>(owner)->m_pRacer, state, event, starting);
	}
}

// the swoosh sounds (side, overhang, tunnel) (its dynamic initializer)
unsigned int g_GameAudioManager_SwooshSounds[8] =
{
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Side"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Side"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Side"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Overhang"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Overhang"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Overhang"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Tunnel"),
	SlAudio_Wwise::GetIDFromString("Play_Swoosh_Tunnel")
};      // 0x00BD0AB4
// the environment effects (reverbs, echoes): the Wwise ids of their aux buses
unsigned int g_GameAudioManager_EnvironmentEffects[] = {
	SlAudio_Wwise::GetIDFromString("Cave_Reverb"),
	SlAudio_Wwise::GetIDFromString("Canyon_Echo"),
	SlAudio_Wwise::GetIDFromString("Cave_ReverbCheap"),
	SlAudio_Wwise::GetIDFromString("Monkey_Ball_Air_Compression"),
	SlAudio_Wwise::GetIDFromString("Monkey_Ball_UnderRoad"),
	SlAudio_Wwise::GetIDFromString("Space_Garage")
};                                                          // 0x00BD0AD4
unsigned int g_GameAudioManager_VoiceKindCharacterA = Hash("teamfortress");                         // 0x00BD0A34
unsigned int g_GameAudioManager_VoiceKindCharacterB = Hash("segabot");                         // 0x00BD0A38
unsigned int g_MiiHash = Hash("mii");                                                   // 0x00BD0A3C
unsigned int g_AvatarHash = Hash("avatar");                                                // 0x00BD0A40
unsigned int g_GameAudioManager_AudioFolderName = FnvHashString("Asteroids");                             // 0x00BD0A44
unsigned int g_DopplerHash = FnvHashString("Doppler");  // 0x00BD0A48

unsigned int g_GameAudioManager_VolumeTestIds[3];                    // 0x00BD09E0

extern const char* g_GameAudioManager_AudienceEventNames[31] = {
	"Play_Aud_PlNewLapLast", "Play_Aud_PlNewLapLead", "Play_Aud_PlNewLapOther", "Play_Aud_PlPosOvertake",
	"Play_Aud_PlPosOvertaken", "Play_Aud_PlPosFallsLast", "Play_Aud_PlPosTakesLead", "Play_Aud_PlPosLoseFirstPlace",
	"Play_Aud_PlTargetted", "Play_Aud_PlIncomingAvoided", "Play_Aud_PlWeaponPlayerHit", "Play_Aud_PlWeaponHitOtherPlayer",
	"Play_Aud_PlWeaponMissOtherPlayer", "Play_Aud_PlWeaponHitSelf", "Play_Aud_PlFall_AReachPrecipice", "Play_Aud_PlFall_BStartFall",
	"Play_Aud_PlFall_CRecover", "Play_Aud_PlCollisionGlance", "Play_Aud_PlCollisionOtherCar", "Play_Aud_PlCollisionSuddenStop",
	"Play_Aud_PlRaceFin1st", "Play_Aud_PlRaceFin2ndor3rd", "Play_Aud_PlRaceFinLowPos", "Play_Aud_PlRaceFinLast",
	"Play_Aud_Gen_StartLineup", "Play_Aud_Gen_RaceStart", "Play_Aud_Gen_RaceResults", "Play_Aud_Gen_BigEvent",
	"Play_Aud_ScoringSystemL1", "Play_Aud_ScoringSystemL2", "Play_Aud_ScoringSystemL3"
};               // 0x00B983F8  "Play_Aud_PlNewLapLast", ...

template class WeaponFixedPool<AudioFixedPoolItem>;

unsigned int g_GameAudioManager_EnvironmentEffectCount = sizeof(g_GameAudioManager_EnvironmentEffects) / sizeof(g_GameAudioManager_EnvironmentEffects[0]);  // 0x00B6ACC0
float GameAudioManager::sfMaxIntroTime = 13.0f;                           // 0x00B6ACC4
int g_GameAudio_AmbienceFadeTime = 200;                               // 0x00B6ACC8
int g_GameAudioManager_WeaponAudioPoolCount = 100;                         // 0x00B6ACCC

template WeaponObject* WeaponFixedPool<WeaponObject>::UseType(int);
template WeaponLauncherBase* WeaponFixedPool<WeaponLauncherBase>::UseType(int);

// after the physics step: the Doppler calculator brought up to date (the step time is not used)
void GameAudioManager::OnPostIntegrate(float)
{
	m_pDoppler->Update();
}

unsigned int GameAudioManager::Play2DSound(unsigned int eventId, unsigned int object, unsigned int flags)
{
	return SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(eventId, object, flags);
}

void GameAudioManager::Set2DParameter(unsigned int parameter, float value, unsigned int object)
{
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Set2DParameter(parameter, value, object);
}
// a 2D sound faded out over the time (ms)
void GameAudioManager::Fade2DSound(unsigned int playingId, int fadeMs)
{
	SlAudio_Wwise::StopPlayingID(playingId, fadeMs);
}

void GameAudioManager::SetMusicState(AudioStates state)
{
	if (state == AudioState_Intro)
	{
		m_musicTimer = sfMaxIntroTime;
	}
	m_musicState = static_cast<int>(state);
	const unsigned int value = AudioGameSyncs::GetGameState(static_cast<int>(state));
	const unsigned int group = AudioGameSyncs::GetGameState(AudioState_Interactive_Music);
	SlAudio_Wwise::SetState(group, value);
}

void GameAudioManager::RequestAllStarMusicStart(Racer* racer)
{
	AudioAllStarMusic* const music = m_pAllStarMusic;
	if (music != 0)
	{
		music->RequestStart(racer);
	}
}

void GameAudioManager::RequestAllStarMusicStop(Racer* racer)
{
	AudioAllStarMusic* const music = m_pAllStarMusic;
	if (music != 0)
	{
		music->RequestStop(racer);
	}
}

void GameAudioManager::FadeAllAmbience()
{
	unsigned int* id = m_ambienceIds;
	for (int i = 0; i < 4; ++i, ++id)
	{
		if (*id != 0)
		{
			SlAudio_Wwise::StopPlayingID(*id, g_GameAudio_AmbienceFadeTime);
			*id = 0;
		}
	}
}

// whether the link's waypoint has a marker of the type (the code tests the second waypoint
// through a null object)
int GameAudioManager::GetTrackMarker(Siff::NavData::NavWaypointLink* link, Siff::NavData::NavTrackMarker::eType type)
{
	if (link == 0)
	{
		return 0;
	}
	Siff::NavData::NavWaypoint* const from = link->m_pFrom;
	if (from != 0)
	{
		return from->FindTrackMarker(type) != 0;
	}
	if (link->m_pTo != 0)
	{
		return static_cast<Siff::NavData::NavWaypoint*>(0)->FindTrackMarker(type) != 0;
	}
	return 0;
}

void GameAudioManager::SetObstructionOcclusionValues(SeInstanceTransformNode* node, float occlusion)
{
	const unsigned int object = SeAudio_WwiseManager::GetObjectId(node);
	if (object != 0)
	{
		if (occlusion < 0.0f)
		{
			occlusion = 0.0f;
		}
		else if (occlusion > 1.0f)
		{
			occlusion = 1.0f;
		}
		SlAudio_Wwise::SetObjectObstructionAndOcclusion(object, 0, occlusion, 0.0f);
	}
}

void GameAudioManager::SetMixingState(AudioStates state)
{
	const unsigned int value = AudioGameSyncs::GetGameState(static_cast<int>(state));
	const unsigned int group = AudioGameSyncs::GetGameState(AudioState_MixStates);
	SlAudio_Wwise::SetState(group, value);
}

// qsort order of records starting with a float distance, nearest first (shared with the ring
// race's checkpoint sort)
int __cdecl CompareDistance(const void* a, const void* b)  // 0x006EFEB0
{
	const RacerDistance* const first = static_cast<const RacerDistance*>(a);
	const RacerDistance* const second = static_cast<const RacerDistance*>(b);
	if (first->m_squared > second->m_squared)
	{
		return 1;
	}
	if (first->m_squared < second->m_squared)
	{
		return -1;
	}
	return 0;
}

// SetKillSwitchesActive: every local racer's engine kill switch (16 bytes each) is on, and so are those of the
// AI / remote racers nearest the given racer, as many as the manager allows (sorted by squared distance with
// qsort, the comparator). The racer animation callback (cdecl) forwards a racer's animation events (the racer
// is a member of the animator owner) to the manager's AnimationCallback; while registered
// UnregisterHumanRacerCallbacks takes it from every local racer's animators and clears the flag (the register
// body, which adds it with Racer, is not in the function list).
void GameAudioManager::SetKillSwitchesActive(Racer* racer)
{
	RacerDistance distances[RaceHandler::kMaxRacers];
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		distances[i].m_squared = FLT_MAX;
	}
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		distances[i].m_racer = i;
		Racer* const other = RaceHandler::GetCar(i);
		if (other == 0)
		{
			continue;
		}
		if (other->IsUnderAiControl())
		{
			const SlSimdMath::SlVector4& p = racer->GetPhysPosition();
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(other->GetPhysPosition()) - p;
			distances[i].m_squared = SlSimdMath::Dot3(offset, offset).X();
		}
		else
		{
			m_pKillSwitches[i].m_active = 1;
		}
	}
	qsort(distances, RaceHandler::kMaxRacers, sizeof(RacerDistance), CompareDistance);
	for (int i = 0; i < m_numNearKillSwitches; ++i)
	{
		m_pKillSwitches[distances[i].m_racer].m_active = 1;
	}
}

void GameAudioManager::DebugAddEvent(const SlStringT<char>& text)
{
	DrawEventsOnScreen* const events = m_pDebugEvents;
	if (events != 0 && m_debugEventsOn != 0)
	{
		events->Add(text);
	}
}

void GameAudioManager::AddSoundToDistanceMixer(SeInstanceTransformNode* node, void* sound, int mixType)
{
	AudioDistanceBaseMixing* const mixer = m_pDistanceMixer;
	if (mixer != 0)
	{
		mixer->AddSound(node, sound, static_cast<::eMixType>(mixType));
	}
}

void GameAudioManager::RemoveSoundFromDistanceMixer(SeInstanceTransformNode* node)
{
	AudioDistanceBaseMixing* const mixer = m_pDistanceMixer;
	if (mixer != 0)
	{
		mixer->RemoveSound(node, 0, ::kMix_VoiceVolume);
	}
}

void GameAudioManager::AddSoundToOcclusionMgr(SeInstanceTransformNode* node, void* owner, int type)
{
	if (m_occlusionOn != 0)
	{
		AudioOcclusionManager* const occlusion = m_pOcclusion;
		if (occlusion != 0)
		{
			occlusion->AddSound(node, owner, type);
		}
	}
}

void GameAudioManager::RemoveSoundFromOcclusionMgr(SeInstanceTransformNode* node, void* owner, int type)
{
	AudioOcclusionManager* const occlusion = m_pOcclusion;
	if (occlusion != 0)
	{
		occlusion->RemoveSound(node, owner, type);
	}
}

// each switch is reset, made active and given the racer of its slot
void GameAudioManager::SetUpEngineKillSwitches()
{
	for (int i = 0; i < kNumKillSwitches; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		m_pKillSwitches[i].Reset();
		m_pKillSwitches[i].m_active = 1;
		m_pKillSwitches[i].m_pRacer = racer;
	}
}

unsigned int GameAudioManager::Play2DSound(const SlStringT<char>& name, unsigned int object, unsigned int flags)
{
	return SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(name.AsChar(), object, flags);
}

// AddAnnouncerEvent: a dialogue entry (0x58 bytes) of the event and argument on the output routing's game object
// (the routing list of WwiseManager, at routing * 4) with a priority, wait and delay.
void GameAudioManager::AddAnnouncerEvent(unsigned int event, unsigned int argument, unsigned char priority, unsigned int wait, unsigned int delay,
	OutputRouting routing, const char* text)
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic != 0)
	{
		return;
	}
	AudioQueueEntryDialogue* const entry
		= new AudioQueueEntryDialogue(event, argument, SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[routing], text);
	if (entry == 0)
	{
		return;
	}
	entry->m_priority = priority;
	entry->m_wait = wait;
	entry->m_delay = delay;
	m_announcerQueue.AddEntry(entry);
}

int GameAudioManager::GetLiquidSwitch()
{
	// the splash sound set of the track's liquid
	if (g_GameConfig.m_pTrack != 0)
	{
		switch (Hash(g_GameConfig.m_pTrack->m_pLiquid))
		{
		case 0x534C4417:
			return static_cast<int>(AudioGameSyncs::GetGameSync(AudioSwitch_Chili_and_Chilli));
		case HASH_ASN_Liquid_Lava:
			return static_cast<int>(AudioGameSyncs::GetGameSync(AudioSwitch_Lava));
		case HASH_ASN_Liquid_Water:
			return static_cast<int>(AudioGameSyncs::GetGameSync(AudioSwitch_Water));
		case HASH_ASN_Liquid_Slime:
			return static_cast<int>(AudioGameSyncs::GetGameSync(AudioSwitch_Slime));
		default:
			break;
		}
	}
	return 0;
}

int GameAudioManager::GetEventId(int baseEvent, int weaponType, unsigned int racerId)
{
	// twenty event slots per weapon type; the all star weapons have their own blocks per character
	if (weaponType != ::kWPN_ROCKET_ALLSTAR && weaponType != ::kWPN_MINE_ALLSTAR && weaponType != ::kWPN_BLAST_ALLSTAR)
	{
		return baseEvent + weaponType * 0x14;
	}
	const AllStarWeaponAudioInfo* const allStarAudio = GameDatabase::GetAllStarWeaponAudio(racerId);
	if (allStarAudio != 0)
	{
		return baseEvent + (allStarAudio->m_allStarId * 5 + 0xEB) * 4;
	}
	return baseEvent;
}

int GameAudioManager::SwooshKindFromHash(unsigned int hash)
{
	int kind = kSwoosh_SmallObjectCenter;
	switch (hash)
	{
	case HASH_AudioSwoosh_SmallObject_Pan:
		kind = kSwoosh_SmallObjectPan;
		break;
	case HASH_AudioSwoosh_MediumObject_Pan:
		kind = kSwoosh_MediumObjectPan;
		break;
	case HASH_AudioSwoosh_LargeObject_Pan:
		kind = kSwoosh_LargeObjectPan;
		break;
	case HASH_AudioSwoosh_SmallObject_Center:
		kind = kSwoosh_SmallObjectCenter;
		break;
	case HASH_AudioSwoosh_MediumObject_Center:
		kind = kSwoosh_MediumObjectCenter;
		break;
	case HASH_AudioSwoosh_LargeObject_Center:
		kind = kSwoosh_LargeObjectCenter;
		break;
	case HASH_AudioSwoosh_EnterTunnel:
		kind = kSwoosh_EnterTunnel;
		break;
	case HASH_AudioSwoosh_ExitTunnel:
		kind = kSwoosh_ExitTunnel;
		break;
	}
	return kind;
}

// PlayVolumeTestSound: the options screen's volume test for a channel (0 effects, 1 speech,
// 2 music) on the "AudioOptionsObject" game object (0xBABB1E), unless that channel's last sound
// is still playing: the ticker, a line of the announcer AN_FE3 (FE_191..194 rising,
// FE_186..190 falling, each cycled by its own counter) as a dynamic sequence, or the pause menu
// sting.
void GameAudioManager::PlayVolumeTestSound(unsigned int channel, bool rising)
{
	static int PosCount = 0;                                               // 0x00BD0AF0
	static int NegCount = 0;                                               // 0x00BD0AEC
	SlAudio_Wwise::RegisterGameObj(kAudioOptionsObject, "AudioOptionsObject");
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(kAudioOptionsObject, count, 0);
	int playing = 0;
	if (count != 0)
	{
		unsigned int* const ids = new unsigned int[count];
		SlAudio_Wwise::GetPlayingIDsFromGameObject(kAudioOptionsObject, count, ids);
		for (unsigned int i = 0; i < count; ++i)
		{
			if (g_GameAudioManager_VolumeTestIds[channel] == ids[i])
			{
				playing = 1;
			}
		}
		delete[] ids;
		if (playing)
		{
			return;
		}
	}
	switch (channel)
	{
	case kVolumeTest_Effects:
	{
		g_GameAudioManager_VolumeTestIds[kVolumeTest_Effects] = SlAudio_Wwise::PostEvent("Play_FE_NAV_ticker", kAudioOptionsObject, 0, 0);
		break;
	}
	case kVolumeTest_Voice:
	{
		unsigned int line = 0;
		const char* const risingLines[4] = { "FE_191", "FE_192", "FE_193", "FE_194" };
		const char* const fallingLines[5] = { "FE_186", "FE_187", "FE_188", "FE_189", "FE_190" };
		const unsigned int announcer = SlAudio_Wwise::GetIDFromString("AN_FE3");
		if (rising)
		{
			line = SlAudio_Wwise::GetIDFromString(risingLines[PosCount % 4]);
			++PosCount;
		}
		else
		{
			line = SlAudio_Wwise::GetIDFromString(fallingLines[NegCount % 5]);
			++NegCount;
		}
		const unsigned int sequence = SlAudio_Wwise::OpenDynamicSequence(kAudioOptionsObject);
		const unsigned int node = SlAudio_Wwise::ResolveDialogueEvent(announcer, &line, 1, sequence);
		SlAudio_Wwise::DynamicPlayListEnqueue(sequence, node);
		SlAudio_Wwise::PlayDynamicSequence(sequence);
		SlAudio_Wwise::CloseDynamicSequence(sequence);
		g_GameAudioManager_VolumeTestIds[kVolumeTest_Voice] = sequence;
		break;
	}
	case kVolumeTest_Crowd:
	{
		if (!rising)
		{
			g_GameAudioManager_VolumeTestIds[kVolumeTest_Crowd] = SlAudio_Wwise::PostEvent("Play_pausemenu_neg", kAudioOptionsObject, 0, 0);
		}
		else
		{
			g_GameAudioManager_VolumeTestIds[kVolumeTest_Crowd] = SlAudio_Wwise::PostEvent("Play_pausemenu_pos", kAudioOptionsObject, 0, 0);
		}
		break;
	}
	}
}

void GameAudioManager::QuitFromRace()
{
	m_audienceQueue.ClearAllEntries();
	m_announcerQueue.ClearAllEntries();
	for (int i = 0; i < 10; ++i)
	{
		m_voiceQueues[i].ClearAllEntries();
	}
}

// the sound effects volume: the aux bus of every environment effect (reverbs, echoes) gets it on
// all its speakers
void SetSoundEffectsVolume(float volume)
{
	volume = volume + 0.0f;
	SpeakerVolumes volumes;
	volumes.m_frontLeft = volume;
	volumes.m_frontRight = volume;
	volumes.m_centre = volume;
	volumes.m_rearLeft = volume;
	volumes.m_rearRight = volume;
	volumes.m_sideLeft = volume;
	volumes.m_sideRight = volume;
	volumes.m_lfe = volume;
	for (unsigned int i = 0; i < g_GameAudioManager_EnvironmentEffectCount; ++i)
	{
		SlAudio_Wwise_SetAuxBusVolumes(g_GameAudioManager_EnvironmentEffects[i], &volumes);
	}
}

// one listener per view in use; each local racer's vehicle sounds go to its own view's listener

void GameAudioManager::SetAllObjectsToAllListeners()
{
	m_activeListeners = 0;
	const int views = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	for (int i = 0; i < views; ++i)
	{
		m_activeListeners |= 1 << i;
	}
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SetActiveListeners(m_activeListeners);
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		RacerAudio* const audio = static_cast<RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO));
		if (audio != 0)
		{
			const unsigned int mask = 1 << view;
			audio->SetListenersMask(VehicleAudioDefNodes_Engine, mask);
			audio->SetListenersMask(VehicleAudioDefNodes_SurfaceContact, mask);
			audio->SetListenersMask(VehicleAudioDefNodes_Driver, mask);
		}
	}
}

// the switches update and go inactive; the racers' current ones are made active again
void GameAudioManager::UpdateEngineKillSwitches(float dt)
{
	for (int i = 0; i < kNumKillSwitches; ++i)
	{
		m_pKillSwitches[i].Update(dt);
		m_pKillSwitches[i].m_active = 0;
	}
	for (int i = 0; i < kNumKillSwitches; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI)
			{
				SetKillSwitchesActive(racer);
			}
		}
	}
}

void GameAudioManager::OrphanWeaponAudio(WeaponObject* weapon)
{
	unsigned int index = 0;
	for (int step = 0; step < kPoolSteps; ++step)
	{
		FixedPoolObjectBase<AudioFixedPoolItem>* object = 0;
		if (m_weaponAudioPool.GetNextInUseObject(&index, &object))
		{
			AudioFixedPoolItem* const item = static_cast<AudioFixedPoolItem*>(object);
			if (item->m_pWeapon == weapon)
			{
				item->SetOrphaned();
			}
		}
	}
}

// A racer going fast enough through a swoosh trigger: the side swooshes need a wall within 5 metres to either
// side, and pan to the nearer one unless the two are about as far away. The switch names the kind of trigger,
// the speed above the threshold (as a share of the top speed) sets the intensity.

void GameAudioManager::TriggerSwooshSoundOnRacer(Racer* racer, unsigned int triggerHash)
{
	static float gRatioThreshold = 0.6f;                                    // 0x00B6B174

	float leftDistance = 0.0f;
	float rightDistance = 0.0f;
	const float topSpeed = static_cast<float>(racer->m_topSpeedMph * 0.44707575f);
	const float ratio = racer->GetVehicleSpeedMps() / topSpeed;
	int fastEnough = 1;
	int sideSwoosh = 0;
	float intensity = 0.0f;
	if (gRatioThreshold > ratio)
	{
		fastEnough = 0;
	}
	else
	{
		const float share = (ratio - gRatioThreshold) / (1.0f - gRatioThreshold);
		intensity = (share < 0.0f ? 0.0f : (share > 1.0f ? 1.0f : share)) * 100.0f;
	}
	const int kind = SwooshKindFromHash(triggerHash);
	if (kind == 0 || kind == 1 || kind == 2)
	{
		using namespace SlSimdMath;
		const SlBody* const body = racer->GetPhysicsBody();
		SlVector4 right;
		right.m = (Normalise3(SlVec(body->m_shapeTransform.row[0])) * 5.0f).m;
		SlVector4 left;
		left.m = (SlVec(right.m) * -1.0f).m;
		if (m_swooshRay.RayCast(racer->GetPhysPosition(), left, CollisionTypes_World | CollisionTypes_Unknown4, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			leftDistance = m_swooshRay.m_pResults->m_distance;
		}
		const int rightHit = m_swooshRay.RayCast(racer->GetPhysPosition(), right, CollisionTypes_World | CollisionTypes_Unknown4, 0, 0, 0.0f, 0xFFFFFFFF);
		if (rightHit != 0)
		{
			rightDistance = m_swooshRay.m_pResults->m_distance;
		}
		if ((rightHit == 0 || rightDistance == 0.0f) && leftDistance == 0.0f)
		{
			return;
		}
	}
	if (fastEnough == 0)
	{
		return;
	}
	const unsigned int object = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0];
	int group = AudioSwitch_Swoosh_Side_Overhang_Size;
	int state = -1;
	switch (kind)
	{
	case kSwoosh_SmallObjectPan:
		sideSwoosh = 1;
		state = AudioSwitch_Small;
		break;
	case kSwoosh_SmallObjectCenter:
		state = AudioSwitch_Small;
		break;
	case kSwoosh_MediumObjectPan:
		sideSwoosh = 1;
		state = AudioSwitch_Med_2;
		break;
	case kSwoosh_MediumObjectCenter:
		state = AudioSwitch_Med_2;
		break;
	case kSwoosh_LargeObjectPan:
		sideSwoosh = 1;
		state = AudioSwitch_Big;
		break;
	case kSwoosh_LargeObjectCenter:
		state = AudioSwitch_Big;
		break;
	case kSwoosh_EnterTunnel:
		group = AudioSwitch_Swoosh_Tunnels;
		state = AudioSwitch_Enter;
		break;
	case kSwoosh_ExitTunnel:
		group = AudioSwitch_Swoosh_Tunnels;
		state = AudioSwitch_Exit;
		break;
	}
	if (state != -1)
	{
		const unsigned int stateId = AudioGameSyncs::GetGameSync(state);
		SlAudio_Wwise::SetSwitch(AudioGameSyncs::GetGameSync(group), stateId, object);
	}
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(g_GameAudioManager_SwooshSounds[kind], 0, 0);
	SlAudio_Wwise::SetRTPCValue(AudioGameSyncs::GetRTCP(AudioRTCP_Swoosh_Speed), intensity, SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0]);
	if (0.0f < rightDistance && 0.0f < leftDistance)
	{
		const float difference = rightDistance - leftDistance;
		if ((!(difference > 0.0f) ? -difference : difference) < 0.2f)
		{
			return;
		}
	}
	if (sideSwoosh != 0)
	{
		const float pan = !(leftDistance > rightDistance) ? 0.0f : 100.0f;
		SlAudio_Wwise::SetRTPCValue(AudioGameSyncs::GetRTCP(AudioRTCP_Swoosh_Pan), pan, SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0]);
	}
}

// (with audio) the sliders go to full when the game asks, then the track's music starts once
void GameAudioManager::PlayMusic()
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_enabled == 0)
	{
		return;
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo != 0)
	{
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_SFX").AsChar(), 100.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Music").AsChar(), 100.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Announcer").AsChar(), 100.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Audience").AsChar(), 100.0f, 0xFFFFFFFF);
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic == 0 && m_musicPlaying == 0 && g_GameConfig.m_pTrack != 0 &&
		g_GameConfig.m_pTrack->m_pMusic != 0)
	{
		const SlStringT<char> music(g_GameConfig.m_pTrack->m_pMusic);
		m_musicPlaying = Play2DSound(music, 1, 0);
	}
}

void GameAudioManager::StopMusic()
{
	if (g_GameConfig.m_pTrack == 0 || g_GameConfig.m_pTrack->m_pMusicStop == 0)
	{
		return;
	}
	const SlStringT<char> event(g_GameConfig.m_pTrack->m_pMusicStop);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(event.AsChar(), 0, 0);
	m_musicPlaying = 0;
}

// fades out the ambience of the old state, sets the new state and starts the track's ambience event
// at a random point
void GameAudioManager::ChangeLevelAmbience(AudioStates state)
{
	const TrackInfo* const track = g_GameConfig.m_pTrack;
	if (track == 0)
	{
		return;
	}
	unsigned int* const ids = m_ambienceIds;
	const unsigned int old = m_ambienceState;
	if (ids[old] != 0)
	{
		SlAudio_Wwise::StopPlayingID(ids[old], g_GameAudio_AmbienceFadeTime);
		ids[old] = 0;
	}
	m_ambienceState = static_cast<unsigned int>(state);
	const unsigned int value = AudioGameSyncs::GetGameState(static_cast<int>(state));
	SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_Ambience2D), value);
	unsigned long event;
	{
		const SlStringT<char> name(track->m_pAmbienceEvent);
		event = SlAudio_Wwise::GetIDFromString(name.AsChar());
	}
	{
		const SlStringT<char> name(track->m_pAmbienceEvent);
		ids[m_ambienceState] =
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(name.AsChar(), 0, 0);
	}
	const float position = m_random.genrand_f32(0.0f, 1.0f);
	SlAudio_Wwise::SeekOnEvent(static_cast<unsigned int>(event), SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0],
		position, false);
}

void GameAudioManager::StartLevelAmbience()
{
	if (g_GameConfig.m_pTrack == 0)
	{
		return;
	}
	const SlStringT<char> event(g_GameConfig.m_pTrack->m_pAmbience);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(event.AsChar(), 0, 0);
}

// the ambience follows the track marker (eType_AmbienceNone .. AmbienceExterior3) of the segment the first viewport's
// racer is on
void GameAudioManager::UpdateAmbienceChanges()
{
	unsigned int ambience = m_ambienceState;
	for (int i = 0; i < 10; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || static_cast<int>(racer->m_view) != 0)
		{
			continue;
		}
		const NavRacingLineTracker* const tracker = &racer->m_lineTracker;
		if (tracker == 0 || tracker->GetCurrentSeg() == 0)
		{
			continue;
		}
		if (tracker->GetCurrentSeg()->m_pLink == 0)
		{
			continue;
		}
		if (GetTrackMarker(tracker->GetCurrentSeg()->m_pLink, Siff::NavData::NavTrackMarker::eType_AmbienceNone))
		{
			ambience = 0;
		}
		else if (GetTrackMarker(tracker->GetCurrentSeg()->m_pLink, Siff::NavData::NavTrackMarker::eType_AmbienceInterior))
		{
			ambience = 4;
		}
		else if (GetTrackMarker(tracker->GetCurrentSeg()->m_pLink, Siff::NavData::NavTrackMarker::eType_AmbienceExterior1))
		{
			ambience = 1;
		}
		else if (GetTrackMarker(tracker->GetCurrentSeg()->m_pLink, Siff::NavData::NavTrackMarker::eType_AmbienceExterior2))
		{
			ambience = 2;
		}
		else if (GetTrackMarker(tracker->GetCurrentSeg()->m_pLink, Siff::NavData::NavTrackMarker::eType_AmbienceExterior3))
		{
			ambience = 3;
		}
	}
	if (ambience != m_ambienceState)
	{
		ChangeLevelAmbience(static_cast<AudioStates>(ambience));
	}
}

// each racer that is not AI, remote or a plane plays the start line blip on its engine
void GameAudioManager::PlaySingleStartLineBlip()
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote) || racer->m_driveMode == ::eDriveMode_Plane)
		{
			continue;
		}
		RacerAudio* const audio = static_cast<RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO));
		const SlStringT<char> event("Play_StartlineBlips");
		audio->PlayAudioOnRacerEngine(event.AsChar());
	}
}

void GameAudioManager_ReleaseCharacterVoices(GameAudioManager* manager)
{
	manager->m_voiceDefinition = static_cast<SeAudio_Wwise_Event_DefinitionNode*>(0);
	for (int i = 0; i < 10; ++i)
	{
		SePtr<SeAudio_Wwise_Event_InstanceNode >& voice = manager->m_voiceSounds[i];
		if (voice.Get() != 0)
		{
			voice = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
		}
	}
}

// The audio goes down at the end of a race: every racer's emitters leave the occlusion and distance
// mixing and are let go, and the weapon audio pool's objects are destroyed.
void GameAudioManager::ReleaseRacerSounds()
{
	m_weaponAudioDefinition = 0;
	for (int slot = 0; slot <RaceHandler::kMaxRacers; ++slot)
	{
		for (int emitter = 0; emitter < 2; ++emitter)
		{
			SoundPtr& sound = m_racerSounds[slot * 2 + emitter];
			Racer* const racer = (RaceHandler::m_ppCar != 0 && slot >= 0 && slot < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[slot] : 0;
			if (racer != 0 && m_pOcclusion != 0)
			{
				m_pOcclusion->RemoveSound(sound, racer, OcclusionSound::kKind_Racer);
			}
			if (m_pDistanceMixer != 0)
			{
				m_pDistanceMixer->RemoveSound(sound, 0, ::kMix_VoiceVolume);
			}
			sound = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(0);
		}
	}
	for (int i = 0; i < m_weaponAudioPool.m_poolCount; ++i)
	{
		WeaponFixedPoolItem<AudioFixedPoolItem>& item = m_weaponAudioPool.m_pSlots[i];
		delete item.m_pObject;
		item.m_pObject = 0;
		item.m_inUse = 0;
	}
}

SeAudio_Wwise_ParamControl_InstanceNode* GameAudioManager::CreateWeaponAudio(WeaponObject* weapon)
{
	AudioFixedPoolItem* const item = m_weaponAudioPool.UseType(0);
	if (item == 0)
	{
		return 0;
	}
	item->SetParent(weapon);
	return item->m_pNode;
}

// every item in use is destroyed and freed
void GameAudioManager::ResetWeaponAudioPool()
{
	unsigned int index = 0;
	for (int step = 0; step < kPoolSteps; ++step)
	{
		FixedPoolObjectBase<AudioFixedPoolItem>* object = 0;
		if (m_weaponAudioPool.GetNextInUseObject(&index, &object))
		{
			AudioFixedPoolItem* const item = static_cast<AudioFixedPoolItem*>(object);
			if (item != 0)
			{
				m_weaponAudioPool.Free(item, 0);
			}
		}
	}
}

// the race's audio state back to the start (keepMusic: a restart that keeps the music playing)
void GameAudioManager::Reset(unsigned int keepMusic)
{
	m_leaderDriveMode = 3;
	if (keepMusic == 0)
	{
		m_musicPlaying = 0;
		m_musicState = AudioState_Interactive_Music;
		m_activeListeners = 1;
		m_ambienceState = 0;
		StopMusic();
		GameMusicCB* const musicCallback = m_pMusicCallback;
		if (musicCallback != 0)
		{
			musicCallback->Reset();
		}
	}
	m_musicVolume = 0.0f;
	m_musicFadeTimer = 0.0f;
	m_musicFadeTarget = 0.0f;
	m_random.Seed(0x1B0447C);
	if (m_pWaterAmbience != 0)
	{
		m_pWaterAmbience->Reset();
	}
	if (m_occlusionOn != 0)
	{
		m_pOcclusion->Reset();
	}
	if (m_pDistanceMixer != 0)
	{
		m_pDistanceMixer->Reset();
	}
	if (m_pAllStarMusic != 0)
	{
		m_pAllStarMusic->Reset();
	}
	if (m_pAllStarSoundBanks != 0)
	{
		m_pAllStarSoundBanks->Reset();
	}
	m_audienceQueue.m_killMatches = 1;
	m_announcerQueue.m_killMatches = 1;
	for (int i = 0; i < 10; ++i)
	{
		m_voiceQueues[i].m_killMatches = 1;
	}
	m_restartState = kRestart_None;
	m_restartTimer = 0;
	m_listenerState = 0;
	m_listenerTimer = 0;
}

void GameAudioManager::RestartAudio(unsigned int restart)
{
	Reset(restart);
	m_restartState = restart != 0 ? kRestart_Full : kRestart_Partial;

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0)
		{
			RaceHandler::m_ppCar[i]->m_lap = 0;
		}
	}
}

// The audio listeners of the race views (the original's name SetUpListeners): with more than one view, or
// one shared by several local players (`mode` 1), the split-screen game state (0x16) is set,
// else the single-screen one (0x12); an extra listener (m_listenerState) goes with a racer whose
// pad is a screen of its own (the GamePad) or a shared view. A single view has the Doppler
// calculator on listener 0. Each view's listener is attached to its window, enabled and
// spatialized (the extra one to the window after the views). Split screens are not spatialized:
// each listener gets fixed speaker volumes (dB) by its place on the screen.

void GameAudioManager::SetUpListeners(int numViews, SePtr<SeWindowNode>* windows, unsigned int mode)
{
	if (numViews > 1)
	{
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), AudioGameSyncs::GetGameState(AudioState_SplitScreen));
		m_splitScreenAudio = 1;
		int padScreen = 0;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				const int control = racer->m_control;
				if (control != EControlType_AI && control != EControlType_RemoteAI &&
					control != EControlType_Remote && control != EControlType_None)
				{
					SlGamepad* const pad = racer->GetGamepad();
					if (pad != 0 && pad->IsViewport() != 0)
					{
						padScreen = 1;
						break;
					}
				}
			}
		}
		m_listenerState = padScreen;
	}
	else if (mode == 1 && RaceHandler::GetNumLocalHumanRacers() != 1)
	{
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), AudioGameSyncs::GetGameState(AudioState_SplitScreen));
		m_splitScreenAudio = 1;
		m_listenerState = 1;
	}
	else
	{
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), AudioGameSyncs::GetGameState(AudioState_Normal_DEFAULT));
		m_listenerState = 0;
		m_splitScreenAudio = 0;
	}

	if (numViews == 1 && (mode != 1 || RaceHandler::GetNumLocalHumanRacers() != 1))
	{
		m_pDoppler->SetActive(1);
		m_pDoppler->SetListener(SePtr<SeAudio_Wwise_Listener_InstanceNode>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0)));
	}
	else
	{
		m_pDoppler->SetActive(0);
	}

	for (int i = 0; i < numViews; ++i)
	{
		const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(i));
		if (listener.Get() != 0)
		{
			listener->SetAttachedNode(windows[i].Get());
			listener->SetAudioEnabled(1);
			listener->SetSpatialized(1);
		}
	}
	if (m_listenerState == 1)
	{
		const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(numViews));
		if (listener.Get() != 0)
		{
			listener->SetAttachedNode(windows[numViews].Get());
			listener->SetAudioEnabled(1);
			listener->SetSpatialized(1);
		}
	}

	SePtr<SeAudio_Wwise_Listener_InstanceNode> listener;
	switch (numViews)
	{
	case 1:
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		listener->SetSpatialized(1);
		break;
	case 2:
	{
		// left and right halves
		const float level = 0.0f;
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		listener->SetSpatialized(0);
		const float full = level + -0.0f;
		const float quiet = level - 12.0f;
		const float centre = level - 6.0f;
		const float side = level + level;
		const SpeakerVolumes left = { full, quiet, centre, full, quiet, side, side, centre };
		listener->SetSpeakerVolumes(left);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(1);
		listener->SetSpatialized(0);
		const SpeakerVolumes right = { quiet, full, centre, quiet, full, side, side, centre };
		listener->SetSpeakerVolumes(right);
		break;
	}
	case 3:
	{
		// the top half and the bottom quarters
		const float level = 0.0f;
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		listener->SetSpatialized(0);
		const float front = level - 6.0f;
		const float side = level + level;
		const float mute = level - 96.3f;
		const float lfe = level - 9.0f;
		const SpeakerVolumes top = { front, front, side, mute, mute, side, side, lfe };
		listener->SetSpeakerVolumes(top);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(1);
		listener->SetSpatialized(0);
		const SpeakerVolumes bottomLeft = { side, mute, mute, front, mute, side, side, lfe };
		listener->SetSpeakerVolumes(bottomLeft);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(2);
		listener->SetSpatialized(0);
		const SpeakerVolumes bottomRight = { mute, side, mute, mute, front, side, side, lfe };
		listener->SetSpeakerVolumes(bottomRight);
		break;
	}
	case 4:
	{
		// the quarters
		const float level = 0.0f;
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		listener->SetSpatialized(0);
		const float front = level - 6.0f;
		const float mute = level - 96.3f;
		const float centre = level - 3.0f;
		const float side = level + level;
		const float lfe = level - 12.0f;
		const SpeakerVolumes topLeft = { front, mute, centre, mute, mute, side, side, lfe };
		listener->SetSpeakerVolumes(topLeft);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(1);
		listener->SetSpatialized(0);
		const SpeakerVolumes topRight = { mute, front, centre, mute, mute, side, side, lfe };
		listener->SetSpeakerVolumes(topRight);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(2);
		listener->SetSpatialized(0);
		const SpeakerVolumes bottomLeft = { side, mute, mute, front, mute, side, side, lfe };
		listener->SetSpeakerVolumes(bottomLeft);
		listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(3);
		listener->SetSpatialized(0);
		const SpeakerVolumes bottomRight = { mute, side, mute, mute, front, side, side, lfe };
		listener->SetSpeakerVolumes(bottomRight);
		break;
	}
	}
}

int GameAudioManager::ShouldCreateNode(AutoGenType kind, SePtr<SeInstanceNode > node)
{
	SeInstanceNode* const n = node.Get();
	if (n == 0)
	{
		return 0;
	}
	if (kind == AutoGenType_WeaponPod)
	{
		if (n->GetSE_RTTIPtr()->IsA(WeaponPodInstanceNode::m_SE_RTTI) && static_cast<WeaponPodInstanceNode*>(n)->m_typeHash != 0x54D8412F)
		{
			if (n->GetDefinitionPtr() != 0)
			{
				static_cast<WeaponPodDefinitionNode*>(n->m_pDefinition.Get())->m_sendChildMessages = 1;
			}
			return 1;
		}
	}
	else if (kind == AutoGenType_TransformGate)
	{
		const TriggerPhantomInstanceNode* const trigger = static_cast<const TriggerPhantomInstanceNode*>(n);
		if (n->GetSE_RTTIPtr()->IsA(TriggerPhantomInstanceNode::m_SE_RTTI) && trigger != 0)
		{
			for (int i = 0; i < 8; ++i)
			{
				const unsigned int hash = trigger->m_messageHashes[i];
				if (hash == HASH_TransformBoat || hash == HASH_TransformCar || hash == HASH_TransformPlane)
				{
					return 1;
				}
			}
		}
	}
	else if (kind == AutoGenType_Asteroid)
	{
		if (n->GetSE_RTTIPtr()->IsA(SeInstanceEntityNode::m_SE_RTTI))
		{
			const SePtr<SeGraphNode > parent(n->GetParent());
			const SeGraphNode* const p = parent.Get();
			if (p != 0 && p->GetSE_RTTIPtr()->IsA(SeInstanceFolderNode::m_SE_RTTI) && p->m_uid == g_GameAudioManager_AudioFolderName)
			{
				return 1;
			}
		}
	}
	return 0;
}

void GameAudioManager::AddSoundToDoppler(SePtr<SeInstanceTransformNode> node)
{
	if (m_pDoppler != 0)
	{
		m_pDoppler->Add(SePtr<SeNodeBase>(node.Get()));
	}
}

void GameAudioManager::RemoveSoundFromDoppler(SePtr<SeInstanceTransformNode> node)
{
	if (m_pDoppler != 0)
	{
		m_pDoppler->Remove(SePtr<SeNodeBase>(node.Get()));
	}
}

void GameAudioManager::CreateRumbleDef()
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	::SeAudio_Wwise_ParamControl_DefinitionNode* const definition = SeCreateNode< ::SeAudio_Wwise_ParamControl_DefinitionNode>();
	m_pRumbleDefinition = definition;
	if (definition == 0)
	{
		return;
	}
	definition->SetUidName("SeAudio_RacerRumble_Def", 1);
	m_pRumbleDefinition->m_environmental = 0;
	const SlStringT<char> unknown("(unknown)");
	for (int set = 0; set < 2; ++set)
	{
		const RumbleInfo* const info = GameDatabase::GetRumbleInfo(set);
		if (info == 0)
		{
			continue;
		}
		for (int rumble = 0; rumble < 0x15; ++rumble)
		{
			const bool isUnknown = unknown == SlStringT<char>(reinterpret_cast<const char*>(info->m_events[rumble]));
			if (!isUnknown)
			{
				const SlStringT<char> name(reinterpret_cast<const char*>(info->m_events[rumble]));
				m_pRumbleDefinition->AddEvent(name, MotionFXRumble::GetEventId(rumble, set));
			}
		}
	}
}

// WeaponFixedPool<AudioFixedPoolItem> (WeaponFixedPool.h) is emitted here: its constructor, and
// its destructor and UseType.

template <class T>
T* WeaponFixedPool<T>::UseType(int type)
{
	for (int i = 0; i < m_poolCount; ++i)
	{
		if (m_pSlots[i].m_type == type && m_pSlots[i].m_inUse == 0)
		{
			m_pSlots[i].m_inUse = 1;
			if (m_pSlots[i].m_pObject != 0)
			{
				m_pSlots[i].m_pObject->OnCreate();
			}
			return m_pSlots[i].m_pObject;
		}
	}
	return 0;
}

// InitCharacterVoices: with Wwise up, the "Audio_Character_Voice" event definition (SePtr; its flag set)
// and for each of the ten car slots driven by a user with a
// driver, an event instance of it (CreateInstance(0, 0, 1)) kept in
// the 8 byte slots and initialised.

void GameAudioManager::InitCharacterVoices()
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	m_voiceDefinition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
	if (m_voiceDefinition.Get() == 0)
	{
		return;
	}
	m_voiceDefinition->SetUidName("Audio_Character_Voice", 1);
	m_voiceDefinition->m_environmental = 1;
	for (int i = 0; i < 10; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		const Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer->m_pDriver == 0)
		{
			continue;
		}
		const int driver = racer->m_index;
		if (RaceHandler::m_ppDrivers == 0 || driver < 0 || driver >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppDrivers[driver] == 0)
		{
			continue;
		}
		m_voiceSounds[i] = SePtr<SeAudio_Wwise_Event_InstanceNode >(static_cast<SeAudio_Wwise_Event_InstanceNode* >(m_voiceDefinition->Instance(0, 0, 1).Get()));
		m_voiceSounds[i]->OnUpdate();
	}
}

// AddCharacterVoiceEvent: for the car slot of the racer (whose character has a voice record,
// GameDatabase::GetCharacterVO, and whose slot has a voice instance, in the list at slot * 8) a voice event
// (0x68 bytes) of the record's dialogue event (by name) with the voice line's dialogue argument, on the voice
// instance's game object (given controller mask 1), told whether the racer is human controlled; the line kind is
// 3, or the racer's own value for the two characters. It may wait (the given time) and plays for 6 seconds after
// its delay.
// The voice definition and the ten voice instances are removed; a swoosh surface hash maps to its kind (default 3).
void GameAudioManager::AddCharacterVoiceEvent(Racer* racer, int voice, unsigned int delay, unsigned char priority, unsigned int wait)
{
	for (int i = 0; i < 10; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[i] == 0 || RaceHandler::m_ppCar[i] != racer)
		{
			continue;
		}
		const RacerInfo* const character = racer->m_pRacerInfo;
		if (character == 0 || m_voiceSounds[i].Get() == 0)
		{
			continue;
		}
		const CharacterVOInfo* const record = GameDatabase::GetCharacterVO(character->m_hash);
		if (record == 0)
		{
			continue;
		}
		const unsigned int gameObject = m_voiceSounds[i]->m_gameObject;
		SlAudio_Wwise::SetGameObjControllerMask(gameObject, 1);
		int kind = ::eDriveMode_Any;
		if (character->m_hash == g_GameAudioManager_VoiceKindCharacterA || character->m_hash == g_GameAudioManager_VoiceKindCharacterB)
		{
			kind = racer->m_driveMode;
		}
		AudioCharacerVoiceEvent* const entry = new AudioCharacerVoiceEvent(SlAudio_Wwise::GetIDFromString(record->m_dialogueEvent),
			AudioGameSyncs::GetDialogueArg(voice), gameObject, static_cast<unsigned int>(racer->IsHumanControlled()),
			reinterpret_cast<unsigned int>(m_voiceSounds[i].Get()), kind, 0);
		if (entry == 0)
		{
			continue;
		}
		entry->m_priority = priority;
		entry->m_delay = delay;
		entry->m_wait = wait;
		entry->m_playTime = 6000;
		m_voiceQueues[i].AddEntry(entry);
	}
}

void GameAudioManager::CreateAudioDef()
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	m_weaponAudioDefinition = SeCreateNode< ::SeAudio_Wwise_ParamControl_DefinitionNode>();
	if (m_weaponAudioDefinition == 0)
	{
		return;
	}
	m_weaponAudioDefinition->SetUidName("SeAudio_WeaponDefinition_ParamControlNode", 1);
	m_weaponAudioDefinition->m_environmental = 1;
	const SlStringT<char> unknown("(unknown)");
	int weapon = 0;
	for (int first = 0; first < kWeaponEventIds; first += kWeaponEvents)
	{
		const WeaponAudioInfo* const info = GameDatabase::GetWeaponAudio(weapon);
		if (info != 0)
		{
			for (int event = 0; event < kWeaponEvents; ++event)
			{
				const bool isUnknown = unknown == SlStringT<char>(info->m_events[event]);
				if (!isUnknown)
				{
					const SlStringT<char> name(info->m_events[event]);
					int id;
					if (first == kAllStarWeapon1 || first == kAllStarWeapon2 || first == kAllStarWeapon3)
					{
						const AllStarWeaponAudioInfo* const allStar = GameDatabase::GetAllStarWeaponAudio(0);
						id = allStar != 0 ? event + (allStar->m_allStarId * 5 + kAllStarEventsBase) * 4 : event;
					}
					else
					{
						id = first + event;
					}
					m_weaponAudioDefinition->AddEvent(name, id);
				}
			}
		}
		++weapon;
	}
	for (int i = 0; i < GameDatabase_GetNumAllStarWeaponAudio(); ++i)
	{
		const AllStarWeaponAudioInfo* const info = GameDatabase_GetAllStarWeaponAudio(i);
		if (info == 0)
		{
			continue;
		}
		for (int event = 0; event < kWeaponEvents; ++event)
		{
			const bool isUnknown = unknown == SlStringT<char>(info->m_events[event]);
			if (!isUnknown)
			{
				const SlStringT<char> name(info->m_events[event]);
				const AllStarWeaponAudioInfo* const allStar = GameDatabase::GetAllStarWeaponAudio(info->m_nameHash);
				m_weaponAudioDefinition->AddEvent(name, allStar != 0 ? event + (allStar->m_allStarId * 5 + kAllStarEventsBase) * 4 : event);
			}
		}
	}
}

// CreateAudioInstPtr: a new instance of the weapon audio definition named "WeaponAudio_Pool_Node_<n>"
// (a running count; definition CreateInstance(name, 0, 1)), or null without the definition.
// AddAudienceEvent(GAMAE): the audience event's name (table of 31 events) queued by name, unless the game
// manager has the audience muted.
SePtr<SeNodeBase > GameAudioManager::CreateAudioInstPtr()
{
	::SeAudio_Wwise_ParamControl_DefinitionNode* const definition = m_weaponAudioDefinition;
	if (definition != 0)
	{
		char name[0x80];
		sprintf_s(name, 0x80, "WeaponAudio_Pool_Node_%i", g_GameAudioManager_WeaponAudioPoolCount++);
		const SePtr<SeInstanceNode > created = definition->Instance(name, 0, 1);
		const SePtr<SeNodeBase > node(created.Get());
		return SePtr<SeNodeBase >(node.Get());
	}
	return SePtr<SeNodeBase >();
}

void GameAudioManager::AddAudienceEvent(GAMAE event, unsigned char priority, unsigned int time, bool force)
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic != 0 || 0x1F <= static_cast<int>(event))
	{
		return;
	}
	const SlStringT<char> name(g_GameAudioManager_AudienceEventNames[event]);
	AddAudienceEvent(name, priority, time, force);
}

// The event queues (iSQueuePriTTL, 0x18 bytes each): the audience, the announcer, one per car slot for the character
// voices. Nothing is queued while the game manager mutes the commentary.
// AddAudienceEvent(SlStringT): an audio entry (0x48 bytes) of the named event on the audience game object (the game
// object of WwiseManager) with a priority, how long it may wait and whether a queued duplicate drops it.

void GameAudioManager::AddAudienceEvent(SlStringT<char> name, unsigned char priority, unsigned int wait, bool dropDuplicate)
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic != 0)
	{
		return;
	}
	const unsigned int gameObject = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[1];
	AudioQueueEntry* const entry = new AudioQueueEntry(name, gameObject);
	if (entry != 0)
	{
		entry->m_priority = priority;
		entry->m_dropDuplicate = dropDuplicate;
		entry->m_wait = wait;
		m_audienceQueue.AddEntry(entry);
	}
}

// Each racer's voice and its two emitters stand where the racer is (the emitters heard by the first
// output only). Then the weapon sounds nothing plays any more and whose weapon has gone are given back;
// the pool is walked 32 times over.

void GameAudioManager::UpdateCarAndWeaponBasedAudio()
{
	for (int i = 0; i < 10; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[i] == 0)
		{
			continue;
		}
		const SlSimdMath::SlVec position(RaceHandler::m_ppCar[i]->GetPhysPosition());
		if (m_voiceSounds[i].Get() != 0)
		{
			m_voiceSounds[i].Get()->SignalDirty();
			position.Store(m_voiceSounds[i].Get()->m_world.row[3]);
			m_voiceSounds[i].Get()->OnUpdateWorldTransform();
		}
		for (int emitter = 0; emitter < 2; ++emitter)
		{
			SeAudio_Wwise_ParamControl_InstanceNode* const sound = m_racerSounds[i * 2 + emitter].Get();
			if (sound != 0)
			{
				sound->SetAudioOutputControllerMask(1);
				sound->SignalDirty();
				position.Store(sound->m_world.row[3]);
				sound->OnUpdateWorldTransform();
			}
		}
	}
	for (int pass = 0; pass < 0x20; ++pass)
	{
		unsigned int index = 0;
		FixedPoolObjectBase<AudioFixedPoolItem>* object = 0;
		while (m_weaponAudioPool.GetNextInUseObject(&index, &object))
		{
			AudioFixedPoolItem* const item = static_cast<AudioFixedPoolItem*>(object);
			if (item->m_pNode->IsAnyEventPlaying() == 0 && item->m_orphaned != 0)
			{
				m_weaponAudioPool.Free(item, 0);
			}
		}
	}
}
void GameAudioManager::SetSwitchOnRacer(unsigned int group, unsigned int state, Racer* racer, unsigned int, unsigned int alternate)
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if (racer != 0 && racer == ((RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0))
		{
			SoundPtr sound;
			sound = alternate != 0 ? m_racerSounds[i * 2] : m_racerSounds[i * 2 + 1];
			sound->SetSwitch(group, state);
		}
	}
}

// Construction: the loader joins the pending list, the music callback goes to the Wwise manager,
// the helpers are made (water ambience and splashes, ten engine kill switches, the Doppler
// calculator, the debug event list at 175,300 in lines of 17, occlusion, distance mixing, the
// All-Star music and sound banks), the swoosh ray ("Raymond_McAudio", flags 6) joins the
// collision world, the audience gets its own game object ("AudienceQueueName"), the rumble and
// audio definitions are made and everything is reset.

GameAudioManager::GameAudioManager()
	: m_musicFadeTimer(0.0f),
	m_musicFadeTarget(0.0f),
	m_musicVolume(0.0f),
	m_weaponAudioPool(0x20)
{
	m_pMusicCallback = new GameMusicCB(this);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddMusicObject(m_pMusicCallback);
	m_numNearKillSwitches = 2;
	m_pWaterAmbience = new ::WaterAmbienceManager();
	m_pWaterSplashAudio = new WaterSplashAudioManager();
	m_pKillSwitches = new EngineKillSwitch[10];
	m_pDoppler = new (0x10) DopplerCalcuator();
	m_pDebugEvents = new DrawEventsOnScreen(175.0f, 300.0f, 17.0f);
	m_debugEventsOn = 0;
	m_pOcclusion = new AudioOcclusionManager();
	m_pDistanceMixer = new AudioDistanceBaseMixing();
	m_pAllStarMusic = new AudioAllStarMusic();
	m_pAllStarSoundBanks = new AllStarSoundBanks();
	m_occlusionOn = 1;
	m_callbacksRegistered = 0;
	m_restartDelay = 0;
	m_swooshRay.SetName("Raymond_McAudio");
	m_swooshRay.SetCollisionFlags(CollisionTypes_World | CollisionTypes_Unknown4);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_swooshRay);

	SlStringT<char> name("AudienceQueueName");
	m_audienceGameObject = name.GetHash();
	SlAudio_Wwise::RegisterGameObj(m_audienceGameObject, name.AsChar());
	CreateRumbleDef();
	CreateAudioDef();
	for (int i = 0; i < 4; ++i)
	{
		m_ambienceIds[i] = 0;
	}
	m_splitScreenAudio = 0;
	Reset(0);
}

// Every frame: the front end's jingle check, then by restart state
//   None running: the music follows the first racer still racing (not finished, retired or
//     spectating, no status 0x40), once the race runs (state 9) or the music timer ran out: by the
//     track's music kind the leader's drive mode (0: state 12 on the world's audio manager; 1: car
//     8, boat 11, plane 7) or the lap's state (unless already playing it or in state 6); then the
//     engine kill switches (in a race situation), water ambience and splashes, ambience changes,
//     the debug events, occlusion, distance mixing, All-Star music and banks, car and weapon audio
//     and the speech queues (audience, announcer, ten voices) by the frame time in milliseconds;
//   Partial / Full restart (Full: the level ambience restarts and every sound stops) -> Wait, five
//     frames; Wait counts down -> Start; Start the sound manager's game start (retriggers allowed
//     meanwhile), the racers' audio reset, all ambience faded and the level ambience back -> None.
void GameAudioManager::Update(float dt)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateJingleCheck();
	switch (m_restartState)
	{
	case kRestart_None:
	{
		if (RaceHandler::GetCurrentStateID() == StateID_PlayGame || m_musicTimer <= 0.0f)
		{
			const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
			for (unsigned int i = 0; i < numRacers; ++i)
			{
				const int index = static_cast<int>(i);
				if (RaceHandler::m_ppCar == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
				{
					continue;
				}
				Racer* const racer = RaceHandler::m_ppCar[index];
				if (racer == 0 || racer->m_control == EControlType_AI ||
					racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote ||
					(racer->m_statusController.m_activeStatusMask & 0x40) != 0)
				{
					continue;
				}
				const TrackInfo* const track = g_GameConfig.m_pTrack;
				switch (track->m_musicKind)
				{
				case TrackInfo::kMusicType_BasicLoop:
					if (racer->m_driveMode != m_leaderDriveMode)
					{
						m_leaderDriveMode = racer->m_driveMode;
						if (m_musicState != AudioState_Basic_Looping)
						{
							RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Basic_Looping);
						}
					}
					break;
				case TrackInfo::kMusicType_DriveMode:
					if (racer->m_driveMode != m_leaderDriveMode)
					{
						m_leaderDriveMode = racer->m_driveMode;
						switch (racer->m_driveMode)
						{
						case ::eDriveMode_Car:
							SetMusicState(AudioState_Car);
							break;
						case ::eDriveMode_Plane:
							SetMusicState(AudioState_Plane);
							break;
						case ::eDriveMode_Boat:
							SetMusicState(AudioState_Boat);
							break;
						}
					}
					break;
				case TrackInfo::kMusicType_PerLap:
					if (static_cast<unsigned int>(racer->m_lap) < static_cast<unsigned int>(track->m_numLapStates))
					{
						const int state = track->m_lapStates[racer->m_lap];
						if (m_musicState != AudioState_ALLSTAR && m_musicState != state)
						{
							SetMusicState(static_cast<AudioStates>(state));
						}
					}
					break;
				}
				break;
			}
		}
		if (RaceHandler::m_eRaceSituation != ::eRaceSituation_None)
		{
			UpdateEngineKillSwitches(dt);
		}
		m_pWaterAmbience->Update();
		m_pWaterSplashAudio->Update(dt);
		UpdateAmbienceChanges();
		m_pDebugEvents->Update();
		m_pOcclusion->Update(1.0f);
		m_pDistanceMixer->Update(1.0f);
		m_pAllStarMusic->Update();
		m_pAllStarSoundBanks->Update();
		UpdateCarAndWeaponBasedAudio();
		const unsigned int ms = static_cast<unsigned int>(dt * 1000.0f);
		m_audienceQueue.Update(ms);
		m_announcerQueue.Update(ms);
		for (int i = 0; i < 10; ++i)
		{
			m_voiceQueues[i].Update(ms);
		}
		break;
	}
	case kRestart_Partial:
	case kRestart_Full:
	{
		SeAudio_WwiseManager* const sound = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
		if (sound != 0)
		{
			if (m_restartState == kRestart_Full)
			{
				StartLevelAmbience();
				sound->StopAllSounds(true);
			}
			else
			{
				sound->StopAllSounds(false);
			}
		}
		m_restartState = kRestart_Wait;
		m_restartDelay = 5;
		break;
	}
	case kRestart_Wait:
		--m_restartDelay;
		if (m_restartDelay <= 0)
		{
			m_restartState = kRestart_Start;
		}
		break;
	case kRestart_Start:
	{
		SeAudio_WwiseManager* const sound = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
		if (sound != 0)
		{
			sound->m_allowRetrigger = 1;
			sound->OnGameStart(0);
		}
		sound->m_allowRetrigger = 0;
		RaceHandler::ResetRacerAudio();
		FadeAllAmbience();
		ChangeLevelAmbience(AudioState_Ambience2D);
		m_restartState = kRestart_None;
		break;
	}
	}
}

// The output (speaker) a 2D sound of a racer or controller goes to: the console's second screen
// routing. The PC has one output, so both return 0 (SeNodeBase::Register).
OutputRouting GameAudioManager::Get2DOutputIndexFromRacer(Racer* racer, int soundCategory)
{
	(void)racer;
	(void)soundCategory;
	return OutputRouting_Main;
}

OutputRouting GameAudioManager::GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlTypes control, int soundCategory)
{
	(void)control;
	(void)soundCategory;
	return OutputRouting_Main;
}

// The controller speaker masks (Wii U: the racer's control type and the sound category pick the pad speakers);
// the PC build has one output: both return 1 (ICF-folded at 005C3580 with the other "mov eax, 1; ret 8" bodies).
unsigned int GameAudioManager::GetCtrlrMaskFromRacer(Racer* racer, int soundCategory)
{
	if (racer == 0)
	{
		return 1;
	}
	return GetAudioCtrlrMaskFromControllerTypeAndSoundCat(static_cast<EControlTypes>(racer->m_control), soundCategory);
}

unsigned int GameAudioManager::GetAudioCtrlrMaskFromControllerTypeAndSoundCat(EControlTypes control, int soundCategory)
{
	(void)control;
	(void)soundCategory;
	return 1;
}

int GameAudioManager::IsInListenerView(const SlSimdMath::SlVector4& point)
{
	SeAudio_WwiseManager* const audio = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (audio->m_pListenerDefinition.Get() == 0 || audio->m_pListenerDefinition.Get()->GetInstances()->GetSize() == 0 ||
		audio->m_pListenerDefinition.Get()->GetInstance(0).Get() == 0)
	{
		return 0;
	}
	const SeAudio_Wwise_Listener_InstanceNode* const listener =
		static_cast<const SeAudio_Wwise_Listener_InstanceNode*>(audio->m_pListenerDefinition.Get()->GetInstance(0).Get());
	if (listener->GetAttachedCamera() == 0)
	{
		return 0;
	}
	for (int i = 0; i < 6; ++i)
	{
		if (listener->GetAttachedCamera()->m_frustumPlanes[i].DistanceTo(point) < 0.0f)
		{
			return 0;
		}
	}
	return 1;
}

// Every live Wwise instance whose definition carries the doppler tag joins the doppler calculator.

void GameAudioManager::AddTaggedSoundsToDoppler()
{
	SeAudio_WwiseManager* const manager = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator tree = manager->m_pInstances->begin(); tree != manager->m_pInstances->end(); ++tree)
	{
		SeInstanceNode* const node = static_cast<SeInstanceNode*>(tree->second);
		if (node->GetDefinitionPtr() != 0)
		{
			const char* tag = node->m_pDefinition->m_pTag;
			if (tag == 0)
			{
				tag = "NoTag";
			}
			unsigned int hash = kFnvOffsetBasis;
			for (; *tag != 0; ++tag)
			{
				hash = hash * kFnvPrime ^ static_cast<int>(*tag);
			}
			if (hash == g_DopplerHash)
			{
				const SePtr<SeNodeBase> sound(node);
				if (m_pDoppler != 0)
				{
					m_pDoppler->Add(sound);
				}
			}
		}
	}
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();
}

// a human racer's animation events (when they start) play the squash, shock, flip and spin sounds
void GameAudioManager::AnimationCallback(Racer* racer, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes event, unsigned int starting)
{
	if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote))
	{
		return;
	}
	switch (event)
	{
	case HASH_Anim_Squash_Out_Of_Squash:
		if (starting != 0)
		{
			PlaySoundOnRacer("Play_FX_UnSquash", racer, 1, 1);
		}
		break;
	case HASH_Anim_In_Electrocuted:
		if (starting != 0)
		{
			PlaySoundOnRacer("Play_player_electric_shock", racer, 1, 1);
		}
		break;
	case HASH_Anim_Flipout:
		if (starting != 0)
		{
			switch (racer->m_driveMode)
			{
			case ::eDriveMode_Car:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Car), racer, 0, 1);
				break;
			case ::eDriveMode_Plane:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Plane), racer, 0, 1);
				break;
			case ::eDriveMode_Boat:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Boat), racer, 0, 1);
				break;
			}
			PlaySoundOnRacer("Play_FlipOut", racer, 1, 1);
		}
		break;
	case HASH_Anim_Squash_Into_Squash:
		if (starting != 0)
		{
			PlaySoundOnRacer("Play_FX_Squash", racer, 1, 1);
		}
		break;
	case HASH_Anim_Spinout_Right:
	case HASH_Anim_Spinout_Left:
		if (starting != 0)
		{
			switch (racer->m_driveMode)
			{
			case ::eDriveMode_Car:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Car), racer, 0, 1);
				break;
			case ::eDriveMode_Plane:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Plane), racer, 0, 1);
				break;
			case ::eDriveMode_Boat:
				SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Boat), racer, 0, 1);
				break;
			}
			PlaySoundOnRacer("Play_SpinOut", racer, 1, 1);
		}
		break;
	}
}

// The instances of the audio definitions: 32 items for the weapons' pool, and two sounds for each
// of the ten racer slots. The sounds of a racer are heard through the occlusion manager; the first
// of a racer a player drives (not the AI's or a remote's) also goes through the distance mixer.
void GameAudioManager::CreateAudioInstances()
{
	const int kPoolItems = 0x20;

	for (int created = 0; created < kPoolItems; ++created)
	{
		AudioFixedPoolItem* const item = new (0x10) AudioFixedPoolItem();
		if (item == 0)
		{
			continue;
		}
		item->m_pNode = CreateAudioInstPtr();
		SeNodeBase* const node = item->m_pNode.Get();
		node->OnUpdate();
		for (int i = 0; i < m_weaponAudioPool.m_poolCount; ++i)
		{
			if (m_weaponAudioPool.m_pSlots[i].m_pObject == 0)
			{
				m_weaponAudioPool.m_pSlots[i].m_pObject = item;
				m_weaponAudioPool.m_pSlots[i].m_type = 0;
				break;
			}
		}
	}

	for (int slot = 0; slot <RaceHandler::kMaxRacers; ++slot)
	{
		for (int emitter = 0; emitter < 2; ++emitter)
		{
			SoundPtr& sound = m_racerSounds[slot * 2 + emitter];
			sound = CreateAudioInstPtr();
			SeNodeBase* const node = sound.Get();
			node->OnUpdate();
			Racer* const racer = RaceHandler::GetCar(slot);
			if (racer == 0)
			{
				continue;
			}
			const GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
			if (audio->m_occlusionOn != 0 && audio->m_pOcclusion != 0)
			{
				audio->m_pOcclusion->AddSound(sound.Get(), racer, OcclusionSound::kKind_Racer);
			}
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote && emitter == 0 && m_pDistanceMixer != 0)
			{
				m_pDistanceMixer->AddSound(m_racerSounds[slot * 2].Get(), 0, ::kMix_WeaponFireExpire);
			}
		}
	}
}

// MoveSwooshTriggers: outside the tools, every trigger phantom tagged "Swoosh" that follows a racing
// line is moved back along the track by the given time at 44 units a second (67.05 on a line that
// is flagged 8 but neither 0x10 nor 0x20): its tracker is brought to the trigger first, then the
// trigger is moved against the track's direction there and the tracker updated again.

void GameAudioManager::MoveSwooshTriggers(float time)
{
	using namespace SlSimdMath;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	const SlStringT<char> swoosh("Swoosh");
	SeManagerBase* const manager = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = manager->m_pInstances->begin(); node != manager->m_pInstances->end(); ++node)
	{
		TriggerPhantomInstanceNode* const trigger = static_cast<TriggerPhantomInstanceNode*>(node->second);
		if (trigger->GetSE_RTTIPtr()->IsA(TriggerPhantomInstanceNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		const SlStringT<char> tag(trigger->GetTag());
		const SeWeakPtr<NavRacingLineTracker > tracker = trigger->m_pTracker;
		if (tag == swoosh && tracker != 0)
		{
			float distance = time * 44.0f;
			const Siff::NavData::NavRacingLine* const line = tracker->m_location.m_pLine;
			if (line != 0)
			{
				if ((line->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Car) != 0)
				{
					distance = time * 44.0f;
				}
				else if ((line->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Boat) != 0)
				{
					distance = time * 44.0f;
				}
				else if ((line->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Plane) != 0)
				{
					distance = time * 67.05f;
				}
			}
			SlSimdMath::SlMatrix4 matrix;
			CopyMatrix(matrix, trigger->m_local);
			trigger->m_bInheritTransforms = 0;
			tracker->UpdatePosition(matrix.row[3], 0);
			trigger->OnUpdate();
			SlSimdMath::SlVector4 direction;
			tracker->GetTrackDir(&direction);
			(SlVec::Splat(-distance) * SlVec(direction) + SlVec(matrix.row[3])).Store(matrix.row[3]);
			SlSimdMath::CopyMatrix(trigger->m_local, matrix);
			trigger->m_bLocalChanged = 1;
			trigger->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(trigger->m_initialMatrix, trigger->m_local);
			}
			tracker->UpdatePosition(matrix.row[3], 0);
			trigger->OnUpdate();
		}
	}
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();
}

void GameAudioManager::UpdatePlayStartLineBlips(float)
{
}

void GameAudioManager::GatherResources()
{
	SePhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON;
	bool used[kSurfaceCount + 0xC] = {};
	physics->m_definitionLock.Lock();
	++physics->m_definitionWalks;
	for (SeManagedNodeMap::const_iterator node = physics->m_pDefinitions->begin(); node != physics->m_pDefinitions->end(); ++node)
	{
		SeNodeBase* const object = node->second;
		if (object->GetSE_RTTIPtr()->IsA(SeDefinitionCollisionNode::m_SE_RTTI))
		{
			const SlResourceCollision* const collision = static_cast<SeDefinitionCollisionNode*>(object)->m_pResource;
			if (collision != 0 && collision->m_shapeType == SlResourceCollision::kShape_Mesh)
			{
				const SlResourceMesh* const mesh = static_cast<const SlResourceMesh*>(collision->m_pShapeData);
				unsigned int count = mesh->m_materialCount;
				const SlResourceMeshMaterial* const* material = mesh->m_ppMaterials;
				for (; count != 0; --count, ++material)
				{
					const unsigned int type = (*material)->m_values[1];
					if (type <= kLastSurface)
					{
						used[type] = true;
					}
				}
			}
		}
	}
	--physics->m_definitionWalks;
	physics->m_definitionLock.Unlock();
	const char* const banks[21] = { 0,
								   "ASN_Surface_Grass.bnk",
								   "ASN_Surface_DeepGrass.bnk",
								   "ASN_Surface_Mud.bnk",
								   "ASN_Surface_Wood.bnk",
								   "ASN_Surface_Cobbles.bnk",
								   "ASN_Surface_Tarmac.bnk",
								   "ASN_Surface_Mud.bnk",
								   "ASN_Surface_Tarmac.bnk",
								   "ASN_Surface_Ice.bnk",
								   "ASN_Surface_Gravel.bnk",
								   "ASN_Surface_Gravel.bnk",
								   "ASN_Surface_Grating.bnk",
								   "ASN_Surface_Metal.bnk",
								   "ASN_Surface_Tarmac.bnk",
								   "ASN_Surface_Snow.bnk",
								   "ASN_Surface_EnergyRoad.bnk",
								   0,
								   "ASN_Surface_Slate.bnk",
								   "ASN_Surface_Stairs.bnk",
								   "ASN_Surface_Glass.bnk" };
	GameDataLoader::AddDynamicResource("ASN_Surface_Tarmac.bnk", ::eResourceType_SoundBank);
	for (int i = 0; i < 21; ++i)
	{
		if (used[i] && banks[i] != 0)
		{
			GameDataLoader::AddDynamicResource(banks[i], ::eResourceType_SoundBank);
		}
		used[i] = false;
	}
}

// How far an entity reaches from its own position: its model's radius, or a child entity's model
// radius plus the distance to it when that goes further.
float GetEntityRadiusWithChildren(SeInstanceEntityNode* entity)
{
	float radius = 0.0f;
	if (entity == 0)
	{
		return radius;
	}
	if (entity->m_pSceneEntity.Get() != 0 && entity->m_pSceneEntity->GetModel().Get() != 0)
	{
		radius = entity->m_pSceneEntity->GetModel()->m_centre.W();
	}
	Se_TPointerArray<SeGraphNode > children;
	SeGraphNodeFindVisitor visitor;
	visitor.m_pArray = &children;
	entity->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, entity->m_pFirstChild.Get());
	for (unsigned int i = 0; i < children.GetSize(); ++i)
	{
		SeInstanceEntityNode* const child = static_cast<SeInstanceEntityNode*>(children[i]);
		if (child->m_pSceneEntity.Get() != 0 && child->m_pSceneEntity->GetModel().Get() != 0)
		{
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(entity->m_world.row[3]) - SlSimdMath::SlVec(child->m_world.row[3]);
			const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
			const float reach = child->m_pSceneEntity->GetModel()->m_centre.W() + distance;
			if (!(radius > reach))
			{
				radius = reach;
			}
		}
	}
	return radius;
}

// A transform gate's sound is turned to face through the gate; an asteroid's is heard out to
// beyond the asteroid (and whatever hangs off it). Both go to the first controller.
void GameAudioManager::SetupAutoAudioNode(AutoGenType type, SePtr<SeInstanceNode > source, SeAudio_Wwise_Event_InstanceNode* node)
{
	if (source.Get() == 0 || node == 0)
	{
		return;
	}
	switch (type)
	{
	case AutoGenType_TransformGate:
	{
		const SlSimdMath::SlVector4* const world = node->m_world.row;
		SlSimdMath::SlVector4* const local = node->m_local.row;
		const SlSimdMath::SlVec flip = SlSimdMath::SlVec::Splat(-1.0f);
		(SlSimdMath::SlVec(world[0]) * flip).Store(&local[0].X());
		SlSimdMath::SlVec(world[1]).Store(&local[1].X());
		(SlSimdMath::SlVec(world[2]) * flip).Store(&local[2].X());
		SlSimdMath::SlVec(g_SlVector4_WAxis).Store(&local[3].X());
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
		SlDebugPrintfNoLevel("Set ctrl mask for transform gate %s to %i\n", node->GetName(), 1);
		SlAudio_Wwise::SetGameObjControllerMask(node->m_gameObject, 1);
		break;
	}
	case AutoGenType_Asteroid:
		node->m_attenuationOverride = GetEntityRadiusWithChildren(static_cast<SeInstanceEntityNode*>(source.Get())) * 1.75f;
		SlAudio_Wwise::SetGameObjControllerMask(node->m_gameObject, 1);
		break;
	}
}

// every local racer's animation events reach the audio (once)
void GameAudioManager::RegisterHumanRacerCallbacks()
{
	if (m_callbacksRegistered != 0)
	{
		return;
	}
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			racer->AddAnimationCallback(RacerAnimationCallback);
		}
	}
	m_callbacksRegistered = 1;
}

void GameAudioManager::UnregisterHumanRacerCallbacks()
{
	if (m_callbacksRegistered == 0)
	{
		return;
	}
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			racer->RemoveAnimationCallback(RacerAnimationCallback);
		}
	}
	m_callbacksRegistered = 0;
}

// Destruction: the event queues are emptied, the listeners let go of their nodes, the music and
// the ambience loops stop (and the level's ambience event plays once more), the character voices
// and prepared events go, the helpers made by the constructor are deleted, the racer sounds and
// the human racers' callbacks are released and the swoosh ray leaves the collision world.

GameAudioManager::~GameAudioManager()
{
	m_audienceQueue.ClearAllEntries();
	m_announcerQueue.ClearAllEntries();
	for (int i = 0; i < 10; ++i)
	{
		m_voiceQueues[i].ClearAllEntries();
	}
	const int views = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	for (int view = 0; view < views; ++view)
	{
		const SePtr<SeAudio_Wwise_Listener_InstanceNode > listener(
			static_cast<SeAudio_Wwise_Listener_InstanceNode*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(view).Get()));
		if (listener.Get() != 0)
		{
			listener->SetAttachedNode(0);
		}
	}
	StopMusic();
	FadeAllAmbience();
	StartLevelAmbience();
	GameAudioManager_ReleaseCharacterVoices(this);
	SlAudio_Wwise::ClearPreparedEvents();
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->RemoveMusicObject(m_pMusicCallback);
	delete m_pMusicCallback;
	m_pMusicCallback = 0;
	delete m_pWaterAmbience;
	m_pWaterAmbience = 0;
	delete m_pWaterSplashAudio;
	m_pWaterSplashAudio = 0;
	delete[] m_pKillSwitches;
	m_pKillSwitches = 0;
	delete m_pDoppler;
	m_pDoppler = 0;
	delete m_pDebugEvents;
	m_pDebugEvents = 0;
	delete m_pOcclusion;
	m_pOcclusion = 0;
	ReleaseRacerSounds();
	UnregisterHumanRacerCallbacks();
	delete m_pDistanceMixer;
	m_pDistanceMixer = 0;
	delete m_pAllStarMusic;
	m_pAllStarMusic = 0;
	delete m_pAllStarSoundBanks;
	m_pAllStarSoundBanks = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_swooshRay);
	g_SlAudio_Wwise_LeftHanded = 0;
}

void GameAudioManager::SetUpGameWorld(bool keep)
{
	if (keep)
	{
		return;
	}
	MoveSwooshTriggers(0.25f);
	RegisterHumanRacerCallbacks();
	InitCharacterVoices();
	CreateAudioInstances();
	g_SlAudio_Wwise_LeftHanded = g_GameConfig.m_mirrored != 0;
	SetAllObjectsToAllListeners();
	AddTaggedSoundsToDoppler();
}

void GameAudioManager::PlaySoundOnRacer(int table, int sound, Racer* racer, unsigned int unlessPlaying, unsigned int alternate)
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if (racer == 0 || racer != ((RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0))
		{
			continue;
		}
		SoundPtr node;
		node = alternate != 0 ? m_racerSounds[i * 2] : m_racerSounds[i * 2 + 1];
		SeAudio_Wwise_ParamControl_InstanceNode* const instance = node.Get();
		if (instance == 0)
		{
			continue;
		}
		int event;
		if (sound == 0x10 || sound == 0x19 || sound == 0x1F)
		{
			const AllStarWeaponAudioInfo* const allStar = GameDatabase::GetAllStarWeaponAudio(racer->m_pRacerInfo->m_hash);
			event = table;
			if (allStar != 0)
			{
				event = table + (allStar->m_allStarId * 5 + kAllStarEventsBase) * 4;
			}
		}
		else
		{
			event = table + sound * kEventSize;
		}
		if (unlessPlaying != 0 && instance->IsPlaying(event) != 0)
		{
			continue;
		}
		instance->PlayEvent(event, 1);
		if (RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn != 0)
		{
			const Wwise_ControlEvent* const played = instance->GetEvent(event);
			if (played != 0)
			{
				DrawEventsOnScreen* const events = RaceHandler::m_pWorld->m_pAudioManager->m_pDebugEvents;
				if (events != 0 && RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn != 0)
				{
					events->Add(played->m_name);
				}
			}
		}
		return;
	}
}

void GameAudioManager::AutoCreateAudioNodes(const char* definitionName, const char* eventName, unsigned int, ::kTriggerType trigger,
	SeManagerBase* manager, const SE_RTTI& type, AutoGenType autoGen, unsigned int definitionUid)
{
	SeAudio_Wwise_Event_DefinitionNode* created = 0;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	manager->m_definitionLock.Lock();
	++manager->m_definitionWalks;
	const SeManagedNodeMap::const_iterator end = manager->m_pDefinitions->end();
	for (SeManagedNodeMap::const_iterator entry = manager->m_pDefinitions->begin(); entry != end; ++entry)
	{
		SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(entry->second);
		if (definition == 0)
		{
			continue;
		}
		for (unsigned int i = 0; i < definition->GetInstances()->GetSize(); ++i)
		{
			const SePtr<SeInstanceNode > instance(definition->GetInstance(i).Get());
			if (!instance->GetSE_RTTIPtr()->IsA(type))
			{
				continue;
			}
			if (definitionUid != 0)
			{
				const SeNodeBase* const owner = instance->GetDefinition();
				if (owner->m_uid != definitionUid)
				{
					continue;
				}
			}
			if (ShouldCreateNode(autoGen, instance) == 0)
			{
				continue;
			}
			if (created == 0)
			{
				created = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
				created->SetUidName(definitionName, 1);
				created->m_environmental = 1;
				SlStringT<char>::IntAssign(created->m_eventName, eventName, SlStringT<char>::IntGetLength(eventName));
				created->m_triggerType = trigger;
				created->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
			}
			const SePtr<SeInstanceNode > sound(static_cast<SeDefinitionNode*>(created)->Instance(0, instance.Get(), 1).Get());
			SetupAutoAudioNode(autoGen, instance, static_cast<SeAudio_Wwise_Event_InstanceNode*>(sound.Get()));
		}
	}
	--manager->m_definitionWalks;
	manager->m_definitionLock.Unlock();
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();
}

// sound nodes for the level's weapon pods, transform gates and asteroids
void GameAudioManager::AutoPlaceNodesForLevel()
{
	AutoCreateAudioNodes("SeAudio_Wwise_Event_Definition_WeaponPodAudioNode", "Play_CollectPickUp", 1, ::kTriggerType_CollisionTrigger,
		WeaponPodManager::ms_pSE_RTTI_SINGLETON, WeaponPodInstanceNode::m_SE_RTTI, AutoGenType_WeaponPod, 0);
	AutoCreateAudioNodes("SeAudio_Wwise_Event_Definition_TransformGate", "Play_TransformGate", 1, ::kTriggerType_PlayOnStartUp,
		TriggerPhantomManager::ms_pSE_RTTI_SINGLETON, TriggerPhantomInstanceNode::m_SE_RTTI, AutoGenType_TransformGate, 0);
	AutoCreateAudioNodes("SeAudio_Wwise_Event_Definition_Asteroid", "Play_Asteroid", 1, ::kTriggerType_PlayOnStartUp,
		SeEntityManager::ms_pSE_RTTI_SINGLETON, SeInstanceEntityNode::m_SE_RTTI, AutoGenType_Asteroid, 0);
}

void GameAudioManager::PlaySoundOnRacer(const char* eventName, Racer* racer, unsigned int, unsigned int alternate)
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if (racer != 0 && racer == ((RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0))
		{
			SoundPtr sound;
			sound = alternate != 0 ? m_racerSounds[i * 2] : m_racerSounds[i * 2 + 1];
			sound->PostEvent(eventName);
		}
	}
}

void GameAudioManager::PlaySoundOnRacer(unsigned int eventID, Racer* racer, unsigned int, unsigned int alternate)
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if (racer != 0 && racer == ((RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0))
		{
			SoundPtr sound;
			sound = alternate != 0 ? m_racerSounds[i * 2] : m_racerSounds[i * 2 + 1];
			sound->PostEvent(eventID);
		}
	}
}

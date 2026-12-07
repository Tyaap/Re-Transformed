#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "WeaponFixedPool.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "Libraries/Race/Source/kWeaponAudioEvent.h"
#include "Libraries/Race/Source/iSAudience/iSQueuePriTTL.h"
#include "OutputRouting.h"
#include "Libraries/Race/Source/EControlTypes.h"
#include "Libraries/Race/Source/AudioStates.h"
#include "GAMAE.h"
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/kTriggerType.h"
#include "AutoGenType.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
class DynamicGameLoader
{
public:
    virtual ~DynamicGameLoader(); // 0x006EFC90
    virtual void GatherResources() = 0;

    DynamicGameLoader();

    // ~DynamicGameLoader();  // 0x006EFC80
};

void GameDataLoader_RemovePending(DynamicGameLoader* loader);  // 0x0072D080
inline DynamicGameLoader::~DynamicGameLoader() { GameDataLoader_RemovePending(this); };  // 0x006EFC80, a header inline (only unwind callers; ~DynamicSoundBank 0x008BFC10 has it in line)

class WaterAmbienceManager;

class AllStarSoundBanks;
class AudioAllStarMusic;
class AudioDistanceBaseMixing;
class AudioFixedPoolItem;
class AudioOcclusionManager;
class DopplerCalcuator;
class DrawEventsOnScreen;
class EngineKillSwitch;
class GameMusicCB;
class Racer;
class SE_RTTI;
class SeAudio_Wwise_Event_DefinitionNode;
class SeAudio_Wwise_Event_InstanceNode;
class SeAudio_Wwise_ParamControl_DefinitionNode;
class SeAudio_Wwise_ParamControl_InstanceNode;
class SeInstanceNode;
class SeInstanceTransformNode;
class SeManagerBase;
class SeNodeBase;
class SeWindowNode;
class WaterSplashAudioManager;
class WeaponObject;
namespace Siff { namespace NavData { class NavWaypointLink; }}
namespace SlSimdMath { class SlVector4; }

class GameAudioManager : public DynamicGameLoader
{
public:
    // PlayVolumeTestSound's channel: the options / pause menu volume slider being moved, named from the callers'
    // sliders (the music slider has no test sound)
    enum
    {
        kVolumeTest_Effects,
        kVolumeTest_Voice,
        kVolumeTest_Crowd,
        kVolumeTest_Music
    };

    // m_restartState: running, a restart (Full also restarts the level ambience and stops every sound), the five
    // frame wait, the game start (Update). Guessed: the names.
    enum
    {
        kRestart_None = 0,
        kRestart_Partial = 1,
        kRestart_Full = 2,
        kRestart_Wait = 3,
        kRestart_Start = 4
    };

    // the swoosh kinds (SwooshKindFromHash), named from the HASH_AudioSwoosh_ trigger names; Guessed: the type name
    enum SwooshKind
    {
        kSwoosh_SmallObjectPan,
        kSwoosh_MediumObjectPan,
        kSwoosh_LargeObjectPan,
        kSwoosh_SmallObjectCenter,
        kSwoosh_MediumObjectCenter,
        kSwoosh_LargeObjectCenter,
        kSwoosh_EnterTunnel,
        kSwoosh_ExitTunnel
    };

    virtual ~GameAudioManager(); // 0x006F5B20
    virtual void GatherResources() override; // 0x006F4AF0

    OutputRouting Get2DOutputIndexFromRacer(Racer *racer, int soundCategory);  // 0x005CF740, folded into a "return 0" stub in the PC build
    unsigned int GetCtrlrMaskFromRacer(Racer *racer, int soundCategory);  // 0x005C3580 (folded: mov eax, 1; ret 8; Wii U 0262F9A8)
    unsigned int GetAudioCtrlrMaskFromControllerTypeAndSoundCat(EControlTypes control, int soundCategory);  // 0x005C3580 (folded; Wii U 0262F97C)
    void UpdatePlayStartLineBlips(float);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by GameState_ShowGrid::OnUpdate)
    int IsInListenerView(const SlSimdMath::SlVector4 &point);  // 0x006F40A0
    void AddTaggedSoundsToDoppler();
    void SetupAutoAudioNode(AutoGenType, SePtr<SeInstanceNode >, SeAudio_Wwise_Event_InstanceNode*);
    OutputRouting GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlTypes control, int soundCategory);
    class WaterAmbienceManager;
    int GetLiquidSwitch();
    static float sfMaxIntroTime;  // 0x00B6ACC4

    void OnPostIntegrate(float);  // 0x006EFCD0
    unsigned int Play2DSound(unsigned int, unsigned int, unsigned int);  // 0x006EFCE0 [callgraph2]
    void Set2DParameter(unsigned int, float, unsigned int);  // 0x006EFCF0
    void Fade2DSound(unsigned int, int);  // 0x006EFD10
    void SetMusicState(AudioStates);  // 0x006EFD30 [callgraph2]
    void RequestAllStarMusicStart(Racer*);  // 0x006EFD70 [file-fp]
    void RequestAllStarMusicStop(Racer*);  // 0x006EFD80
    void FadeAllAmbience();  // 0x006EFD90
    int GetTrackMarker(Siff::NavData::NavWaypointLink*, Siff::NavData::NavTrackMarker::eType);  // 0x006EFDD0
    static void SetObstructionOcclusionValues(SeInstanceTransformNode*, float);  // 0x006EFE20
    void SetMixingState(AudioStates);  // 0x006EFE80 [callgraph2]
    void SetKillSwitchesActive(Racer*);  // 0x006EFEE0
    void DebugAddEvent(const SlStringT<char>&);  // 0x006F0010
    void AddSoundToDistanceMixer(SeInstanceTransformNode*, void*, int);  // 0x006F0030
    void RemoveSoundFromDistanceMixer(SeInstanceTransformNode*);  // 0x006F0040
    void AddSoundToOcclusionMgr(SeInstanceTransformNode*, void*, int);  // 0x006F0060
    void RemoveSoundFromOcclusionMgr(SeInstanceTransformNode*, void*, int);  // 0x006F0080
    void SetUpEngineKillSwitches();  // 0x006F0090
    void AddAnnouncerEvent(unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, OutputRouting, const char*);  // 0x006F00F0 [scored]
    // GetLiquidSwitch();  // 0x006F01D0 [const]
    int GetEventId(int, int, unsigned int);  // 0x006F0240
    int SwooshKindFromHash(unsigned int);  // 0x006F0290
    static void PlayVolumeTestSound(unsigned int, bool);  // 0x006F0320
    void QuitFromRace();  // 0x006F0570
    unsigned int Play2DSound(const SlStringT<char>&, unsigned int, unsigned int);  // 0x006F0650 [callgraph3]
    void SetAllObjectsToAllListeners();  // 0x006F0680
    void UpdateEngineKillSwitches(float);  // 0x006F0740 [scored]
    void OrphanWeaponAudio(WeaponObject*);  // 0x006F07C0
    void TriggerSwooshSoundOnRacer(Racer*, unsigned int);  // 0x006F0820
    void PlayMusic();  // 0x006F0C80 [callgraph2]
    void StopMusic();  // 0x006F0F00
    void ChangeLevelAmbience(AudioStates);  // 0x006F0FD0 [callers2]
    void StartLevelAmbience();  // 0x006F1180
    void UpdateAmbienceChanges();  // 0x006F1240 [scored]
    void PlaySingleStartLineBlip();  // 0x006F1370
    void AddAudienceEvent(SlStringT<char>, unsigned char, unsigned int, bool);  // 0x006F14C0 [callgraph2]
    void ReleaseRacerSounds();  // 0x006F1680
    SeAudio_Wwise_ParamControl_InstanceNode* CreateWeaponAudio(WeaponObject*);  // 0x006F17D0
    void ResetWeaponAudioPool();  // 0x006F1800
    void Reset(unsigned int);  // 0x006F18A0 [const]
    void RestartAudio(unsigned int);  // 0x006F1990 [callgraph2]
    void SetUpListeners(int, SePtr<SeWindowNode >*, unsigned int);  // 0x006F1A00
    int ShouldCreateNode(AutoGenType, SePtr<SeInstanceNode >);  // 0x006F2410
    void AddSoundToDoppler(SePtr<SeInstanceTransformNode >);  // 0x006F2640
    void RemoveSoundFromDoppler(SePtr<SeInstanceTransformNode >);  // 0x006F26D0
    void CreateRumbleDef();  // 0x006F2760
    void AddAudienceEvent(GAMAE, unsigned char, unsigned int, bool);  // 0x006F2950
    void InitCharacterVoices();  // 0x006F2A60
    void AddCharacterVoiceEvent(Racer*, int, unsigned int, unsigned char, unsigned int);  // 0x006F2C10
    void CreateAudioDef();  // 0x006F2DD0
    SePtr<SeNodeBase > CreateAudioInstPtr();  // 0x006F3160
    void UpdateCarAndWeaponBasedAudio();  // 0x006F3280 [file-fp]
    void PlaySoundOnRacer(int, int, Racer*, unsigned int, unsigned int);  // 0x006F3460 [callgraph3]
    void PlaySoundOnRacer(const char*, Racer*, unsigned int, unsigned int);  // 0x006F35F0 [callgraph3]
    void PlaySoundOnRacer(unsigned int, Racer*, unsigned int, unsigned int);  // 0x006F36B0
    void SetSwitchOnRacer(unsigned int, unsigned int, Racer*, unsigned int, unsigned int);  // 0x006F3770
    GameAudioManager();  // 0x006F3840
    void Update(float);  // 0x006F3D80 [callers2]
    // IsInListenerView(const SlSimdMath::SlVector4&);  // 0x006F40A0
    // AddTaggedSoundsToDoppler();  // 0x006F41C0
    void AnimationCallback(Racer*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int);  // 0x006F4340
    void CreateAudioInstances();  // 0x006F44E0
    void MoveSwooshTriggers(float);  // 0x006F4710
    // SetupAutoAudioNode(AutoGenType, SePtr<SeInstanceNode>, SeAudio_Wwise_Event_InstanceNode*);  // 0x006F5070
    void RegisterHumanRacerCallbacks();  // 0x006F5240
    void UnregisterHumanRacerCallbacks();  // 0x006F52A0
    // ~GameAudioManager();  // 0x006F5300
    void SetUpGameWorld(bool);  // 0x006F57A0
    void AutoCreateAudioNodes(const char*, const char*, unsigned int, ::kTriggerType, SeManagerBase*, const SE_RTTI&, AutoGenType, unsigned int);  // 0x006F57F0
    void AutoPlaceNodesForLevel();  // 0x006F5B60

    int m_restartState; // +0x4
    int m_callbacksRegistered; // +0x8
    float m_musicTimer; // +0xC
    int m_musicPlaying; // +0x10
    int m_leaderDriveMode; // +0x14
    GameMusicCB * m_pMusicCallback; // +0x18
    EngineKillSwitch * m_pKillSwitches; // +0x1C
    int m_numNearKillSwitches; // +0x20
    int m_musicState; // +0x24
    float m_musicFadeTimer; // +0x28
    float m_musicFadeTarget; // +0x2C
    float m_musicVolume; // +0x30
    SlQuickRand32 m_random; // +0x34
    ::WaterAmbienceManager * m_pWaterAmbience; // +0x38
    WaterSplashAudioManager * m_pWaterSplashAudio; // +0x3C
    DopplerCalcuator * m_pDoppler; // +0x40
    unsigned int m_activeListeners; // +0x44
    unsigned int m_ambienceState; // +0x48
    unsigned int m_ambienceIds[4]; // +0x4C
    int m_splitScreenAudio; // +0x5C
    DrawEventsOnScreen * m_pDebugEvents; // +0x60
    unsigned int m_debugEventsOn; // +0x64
    AudioOcclusionManager * m_pOcclusion; // +0x68
    unsigned int m_occlusionOn; // +0x6C
    AudioDistanceBaseMixing * m_pDistanceMixer; // +0x70
    AudioAllStarMusic * m_pAllStarMusic; // +0x74
    AllStarSoundBanks * m_pAllStarSoundBanks; // +0x78
    ::SeAudio_Wwise_ParamControl_DefinitionNode * m_pRumbleDefinition; // +0x7C
    SlCollisionRay m_swooshRay; // +0x80
    unsigned int m_audienceGameObject; // +0x2D0
    ::iSQueuePriTTL m_audienceQueue; // +0x2D4
    ::iSQueuePriTTL m_announcerQueue; // +0x2EC
    ::iSQueuePriTTL m_voiceQueues[10]; // +0x304
    ::SeAudio_Wwise_ParamControl_DefinitionNode * m_weaponAudioDefinition; // +0x3F4
    WeaponFixedPool<AudioFixedPoolItem> m_weaponAudioPool; // +0x3F8
    SePtr<SeAudio_Wwise_ParamControl_InstanceNode > m_racerSounds[20]; // +0x400
    SePtr<SeAudio_Wwise_Event_DefinitionNode > m_voiceDefinition; // +0x4A0
    SePtr<SeAudio_Wwise_Event_InstanceNode > m_voiceSounds[10]; // +0x4A8
    int m_restartDelay; // +0x4F8
    int m_restartTimer; // +0x4FC
    int m_listenerState; // +0x500
    int m_listenerTimer; // +0x504
};

void SetSoundEffectsVolume(float volume);                   // 0x006F05B0
int __cdecl CompareDistance(const void* a, const void* b);  // 0x006EFEB0

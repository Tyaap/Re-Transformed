#include "SlAudio_Wwise.h"
#include "SlAudio_Wwise/PcDx9/SlAudio_WwiseInitParams_Platform.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlAudio_WwiseSoundFrameLists.h"
#include "SlAudio_Wwise_LowLevelIO.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlCore/Common/SlStringT.h"
#include "SpeakerVolumes.h"
#include "SlThreadGate.h"
#include "SlAudio_WwiseCallBackObject.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlAudio_Wwise/PcDx9/SlAudio_Wwise_Platform.h"
#include <AK/MotionEngine/Common/AkMotionEngine.h>
#include <AK/Plugin/AkAudioInputSourceFactory.h>
#include <AK/Plugin/AkDelayFXFactory.h>
#include <AK/Plugin/AkMatrixReverbFXFactory.h>
#include <AK/Plugin/AkMeterFXFactory.h>
#include <AK/Plugin/AkMotionGeneratorFactory.h>
#include <AK/Plugin/AkParametricEQFXFactory.h>
#include <AK/Plugin/AkPeakLimiterFXFactory.h>
#include <AK/Plugin/AkRoomVerbFXFactory.h>
#include <AK/Plugin/AkRumbleFactory.h>
#include <AK/Plugin/AkSilenceSourceFactory.h>
#include <AK/Plugin/AkSoundSeedImpactFXFactory.h>
#include <AK/Plugin/AkVorbisFactory.h>
#include <malloc.h>
#include <stdio.h>
#include <new>
#include <string.h>
#include <windows.h>
#include <AK/SoundEngine/Common/AkMemoryMgr.h>
#include <AK/SoundEngine/Common/AkStreamMgrModule.h>
#include <AK/MusicEngine/Common/AkMusicEngine.h>

class EnvironmentVal;

// the Wwise-typed ones: not in SlAudio_Wwise.h, its users don't include the SDK
void SlAkCallBackFn(AkCallbackType type, AkCallbackInfo* info);  // 0x0057E120
void SlAkBankCallBackFn(AkUInt32 bankID, AKRESULT result, AkMemPoolId memPoolID, void* cookie);  // 0x0057E250
void SlAudio_Wwise_InitAkDeviceSettings(const SlAudio_WwiseInitParams* params, AkDeviceSettings* settings);  // 0x0057E340

// The file package I/O objects (SlAudio_Wwise/Common/SlAudio_Wwise_LowLevelIO.h): the
// CAkFilePackageLowLevelIO template (SlAudio_Wwise_FilePackage.h) over the two hooks, instantiated here.
// Every wrapper first checks SlAudio_Wwise::ms_DisableAudio: with the audio
// disabled it does nothing and returns false / 0. Otherwise it forwards to the sound engine and
// turns its AKRESULT into success (AK_Success). The callback objects go to the sound engine as
// the cookie of the file's two C callbacks, SlAkCallBackFn (events, dynamic sequences) and
// SlAkBankCallBackFn (banks).
// SetGameObjControllerMask only reports whether the audio is enabled. The two SeekOnEvent wrappers
// return their success as an int.

int SlAudio_Wwise::ms_DisableAudio;  // 0x00BC4A04  SlAudio_Wwise::ms_DisableAudio
int SlAudio_Wwise::ms_bExitThread;  // 0x00BC4A00  SlAudio_Wwise::ms_bExitThread
int g_SlAudio_Wwise_LeftHanded;  // 0x00BC4A08

// The file package I/O objects: the streamed files' (SlAudio_Wwise::ms_IOHookAsync) and the
// blocking one, whose location holds the banks' paths.
SlAudio_Wwise_AkIOHookAysnc_PackageFile SlAudio_Wwise::ms_IOHookAsync;  // 0x00BC4A10
SlThread_Platform SlAudio_Wwise::ms_AudioUpdateThread;  // 0x00B0AF4C
SlAudio_Wwise_AkIOHookBlocking_PackageFile g_SlAudio_Wwise_ms_IOHookBlocking;  // 0x00BC4A78

SlThreadGate SlAudio_Wwise::ms_AudioUpdateThreadGate;  // 0x00B0AF64  SlAudio_Wwise::ms_AudioUpdateThreadGate
SlSemaphoreSlow g_SlAudio_Wwise_RenderLock;  // 0x00BC4AD8  the audio thread's render lock

int g_SlAudio_Wwise_Started;  // 0x00BC4A0C

// The plug-ins the game's sound banks use, from the SDK's libraries:
// the RoomVerb, SoundSeed Impact, parametric EQ, delay, peak limiter, meter and Matrix reverb
// effects, the Vorbis codec, the audio input, motion generator and silence sources and the
// rumble motion device.
void SlAudio_Wwise_RegisterPlugins()
{
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_ROOMVERB, CreateRoomVerbFX, CreateRoomVerbFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_SOUNDSEEDIMPACT, CreateAkSoundSeedImpactFX, CreateAkSoundSeedImpactFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_PARAMETRICEQ, CreateParametricEQFX, CreateParametricEQFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_DELAY, CreateDelayFX, CreateDelayFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_PEAKLIMITER, CreatePeakLimiterFX, CreatePeakLimiterFXParams);
	AK::SoundEngine::RegisterCodec(AKCOMPANYID_AUDIOKINETIC, AKCODECID_VORBIS, CreateVorbisFilePlugin, CreateVorbisBankPlugin);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeSource, AKCOMPANYID_AUDIOKINETIC, AKSOURCEID_AUDIOINPUT, CreateAudioInputSource, CreateAudioInputSourceParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_METER, CreateMeterFX, CreateMeterFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeEffect, AKCOMPANYID_AUDIOKINETIC, AKEFFECTID_MATRIXREVERB, CreateMatrixReverbFX, CreateMatrixReverbFXParams);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeMotionSource, AKCOMPANYID_AUDIOKINETIC, AKSOURCEID_MOTIONGENERATOR, AkCreateMotionGenerator, AkCreateMotionGeneratorParams);
	AK::MotionEngine::RegisterMotionDevice(AKCOMPANYID_AUDIOKINETIC, AKMOTIONDEVICEID_RUMBLE, AkCreateRumblePlugin);
	AK::SoundEngine::RegisterPlugin(AkPluginTypeSource, AKCOMPANYID_AUDIOKINETIC, AKSOURCEID_SILENCE, CreateSilenceSource, CreateSilenceSourceParams);
}

// The sound engine's event callback handed to the callback object (the cookie) as two words
// and four floats: an event's end gives its event and playing IDs; a music sync point its type,
// playing ID and the beat, bar and grid durations and grid offset. Other callbacks are dropped.
void SlAkCallBackFn(AkCallbackType type, AkCallbackInfo* info)
{
	SlAudio_WwiseCallBackObject* const object = static_cast<SlAudio_WwiseCallBackObject*>(info->pCookie);
	if (object == 0)
	{
		return;
	}
	unsigned int words[2] = { 0, 0 };
	float values[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	switch (type)
	{
	case AK_EndOfEvent:
	{
		const AkEventCallbackInfo* const event = static_cast<const AkEventCallbackInfo*>(info);
		words[0] = event->eventID;
		words[1] = event->playingID;
		object->OnCallBack(static_cast<unsigned int>(info->gameObjID), AK_EndOfEvent, words, values);
		break;
	}
	case AK_MusicSyncBeat:
	case AK_MusicSyncBar:
	case AK_MusicSyncEntry:
	case AK_MusicSyncExit:
	case AK_MusicSyncGrid:
	case AK_MusicSyncUserCue:
	case AK_MusicSyncPoint:
	{
		const AkMusicSyncCallbackInfo* const sync = static_cast<const AkMusicSyncCallbackInfo*>(info);
		values[0] = sync->fBeatDuration;
		values[1] = sync->fBarDuration;
		values[2] = sync->fGridDuration;
		values[3] = sync->fGridOffset;
		words[0] = type;
		words[1] = sync->playingID;
		object->OnCallBack(static_cast<unsigned int>(info->gameObjID), type, words, values);
		break;
	}
	default:
		break;
	}
}

// a bank or preparation finished: the bank and result to the callback object (the cookie),
// with the memory pool as the first word
void SlAkBankCallBackFn(AkUInt32 bankID, AKRESULT result, AkMemPoolId memPoolID, void* cookie)
{
	SlAudio_WwiseCallBackObject* const object = static_cast<SlAudio_WwiseCallBackObject*>(cookie);
	if (object != 0)
	{
		unsigned int words[2] = { static_cast<unsigned int>(memPoolID), 0 };
		float values[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		object->OnCallBack(bankID, result, words, values);
	}
}

void SlAudioAssertHook(const char* expression, const char* fileName, int lineNumber)
{
	SlDebugPrintfNoLevel("\n %s", expression);
	SlDebugPrintfNoLevel("\n %s", fileName);
	SlDebugPrintfNoLevel("\n Line Number: %d", lineNumber);
}

void SlAudio_Wwise_InitAkSettings(const SlAudio_WwiseInitParams* params, AkInitSettings* settings)
{
	AK::SoundEngine::GetDefaultInitSettings(*settings);
	settings->pfnAssertHook = SlAudioAssertHook;
	settings->uMaxNumPaths = params->m_maxNumPaths;
	settings->uDefaultPoolSize = params->m_defaultPoolSize;
	settings->fDefaultPoolRatioThreshold = static_cast<AkReal32>(params->m_defaultPoolRatioThreshold);
	settings->uPrepareEventMemoryPoolID = params->m_prepareEventMemoryPoolID;
	settings->bEnableGameSyncPreparation = params->m_enableGameSyncPreparation;
}

void SlAudio_Wwise_InitAkDeviceSettings(const SlAudio_WwiseInitParams* params, AkDeviceSettings* settings)
{
	AK::StreamMgr::GetDefaultDeviceSettings(*settings);
	settings->uIOMemorySize = params->m_ioMemorySize;
	settings->uIOMemoryAlignment = params->m_ioMemoryAlignment;
	settings->uGranularity = params->m_granularity;
	settings->uSchedulerTypeFlags = params->m_schedulerTypeFlags;
	settings->fTargetAutoStmBufferLength = params->m_targetAutoStmBufferLength;
	settings->uMaxConcurrentIO = params->m_maxConcurrentIO;
	settings->fMaxCacheRatio = params->m_maxCacheRatio;
	SlAudio_Wwise_GetDeviceSettings_Platform(params, settings);
}

bool SlAudio_Wwise::LoadBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	// (AkBankID is an unsigned long, the game's id an unsigned int: the same 32 bits)
	return AK::SoundEngine::LoadBank(name, SlAkBankCallBackFn, callBack, AK_DEFAULT_POOL_ID, reinterpret_cast<AkBankID&>(bankID)) == AK_Success;
}

bool SlAudio_Wwise::UnLoadBank(const char* name, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::UnloadBank(name, SlAkBankCallBackFn, callBack) == AK_Success;
}

bool SlAudio_Wwise::CancelBankCallBack(SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AK::SoundEngine::CancelBankCallbackCookie(callBack);
	return true;
}

// Wwise's id of a game object: 0xFFFFFFFF, all objects, is AK_INVALID_GAME_OBJECT, which is as wide as a pointer.
static AkGameObjectID SlAudio_Wwise_GameObject(unsigned int gameObject)
{
	return gameObject == 0xFFFFFFFF ? AK_INVALID_GAME_OBJECT : static_cast<AkGameObjectID>(gameObject);
}

bool SlAudio_Wwise::RegisterGameObj(unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::RegisterGameObj(SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

bool SlAudio_Wwise::RegisterGameObj(unsigned int gameObject, const char* name)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::RegisterGameObj(SlAudio_Wwise_GameObject(gameObject), name) == AK_Success;
}

bool SlAudio_Wwise::UnRegisterGameObj(unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::UnregisterGameObj(SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

bool SlAudio_Wwise::SetGameObjAttenuationScale(unsigned int gameObject, float scale)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetAttenuationScalingFactor(SlAudio_Wwise_GameObject(gameObject), scale) == AK_Success;
}

// Not in the original: a test run's log of the events posted (SART_AUDIOLOG names the file): "<ms> <event id or name>
// <game object> <playing id> t<thread>", a playing id of 0 a post Wwise refused
namespace
{
	// 0 not looked yet, 1 no log, 2 logging
	volatile LONG s_SlAudio_Wwise_logState = 0;
	FILE* s_SlAudio_Wwise_logFile = 0;

	// the file, opened at the first post (under the lock)
	FILE* SlAudio_Wwise_PostLog()
	{
		if (s_SlAudio_Wwise_logState == 0)
		{
			char path[MAX_PATH];
			const DWORD length = GetEnvironmentVariableA("SART_AUDIOLOG", path, MAX_PATH);
			if (length > 0 && length < MAX_PATH)
			{
				s_SlAudio_Wwise_logFile = fopen(path, "w");
			}
			InterlockedExchange(&s_SlAudio_Wwise_logState, s_SlAudio_Wwise_logFile != 0 ? 2 : 1);
		}
		return s_SlAudio_Wwise_logFile;
	}
	CRITICAL_SECTION* SlAudio_Wwise_PostLogLock()
	{
		static CRITICAL_SECTION s_lock;
		static LONG s_made = 0;
		if (InterlockedCompareExchange(&s_made, 1, 0) == 0)
		{
			InitializeCriticalSection(&s_lock);
			InterlockedExchange(&s_made, 2);
		}
		while (s_made != 2)
		{
			Sleep(0);
		}
		return &s_lock;
	}
	void SlAudio_Wwise_LogPost(const char* name, unsigned int id, unsigned int gameObject, unsigned long playing)
	{
		if (s_SlAudio_Wwise_logState == 1)
		{
			return;
		}
		CRITICAL_SECTION* const lock = SlAudio_Wwise_PostLogLock();
		EnterCriticalSection(lock);
		FILE* const file = SlAudio_Wwise_PostLog();
		if (file != 0)
		{
			if (name != 0)
			{
				fprintf(file, "%lu %s %u %lu", GetTickCount(), name, gameObject, playing);
			}
			else
			{
				fprintf(file, "%lu #%u %u %lu", GetTickCount(), id, gameObject, playing);
			}
			fprintf(file, " t%lu\n", GetCurrentThreadId());
		}
		LeaveCriticalSection(lock);
	}
}

unsigned long SlAudio_Wwise::PostEvent(const char* eventName, unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	const unsigned long playing = AK::SoundEngine::PostEvent(eventName, SlAudio_Wwise_GameObject(gameObject), flags, SlAkCallBackFn, callBack);
	SlAudio_Wwise_LogPost(eventName, 0, gameObject, playing);
	return playing;
}

unsigned long SlAudio_Wwise::PostEvent(unsigned int eventID, unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	const unsigned long playing = AK::SoundEngine::PostEvent(static_cast<AkUniqueID>(eventID), SlAudio_Wwise_GameObject(gameObject), flags, SlAkCallBackFn, callBack);
	SlAudio_Wwise_LogPost(0, eventID, gameObject, playing);
	return playing;
}

void SlAudio_Wwise::CancelEventCallBack(SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		AK::SoundEngine::CancelEventCallbackCookie(callBack);
	}
}

void SlAudio_Wwise::CancelEventCallBack(unsigned int playingID)
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		AK::SoundEngine::CancelEventCallback(playingID);
	}
}

int SlAudio_Wwise::SeekOnEvent(unsigned int eventID, unsigned int gameObject, float percent, bool snapToMarker)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::SeekOnEvent(static_cast<AkUniqueID>(eventID), SlAudio_Wwise_GameObject(gameObject), percent, snapToMarker) == AK_Success;
}

int SlAudio_Wwise::SeekOnEvent(unsigned int eventID, unsigned int gameObject, int position, bool snapToMarker)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::SeekOnEvent(static_cast<AkUniqueID>(eventID), SlAudio_Wwise_GameObject(gameObject), static_cast<AkTimeMs>(position), snapToMarker) == AK_Success;
}

// More wrappers: preparing events and banks (the bank callback with the callback object as its cookie), the
// listeners, the per-frame update, positions from game matrices (rows: up, forward, position; z is negated unless the
// game uses a left-handed frame), and the shutdown: the audio thread is told to stop and waited for, the music and
// sound engines are terminated, then the stream manager with the file package I/O, then the memory manager.
bool SlAudio_Wwise::PrepareEvents(unsigned int* events, unsigned int count, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::PrepareEvent(AK::SoundEngine::Preparation_Load, reinterpret_cast<AkUniqueID*>(events), count, SlAkBankCallBackFn, callBack) == AK_Success;
}

bool SlAudio_Wwise::UnPrepareEvents(unsigned int* events, unsigned int count, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::PrepareEvent(AK::SoundEngine::Preparation_Unload, reinterpret_cast<AkUniqueID*>(events), count, SlAkBankCallBackFn, callBack) == AK_Success;
}

bool SlAudio_Wwise::ClearPreparedEvents()
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::ClearPreparedEvents() == AK_Success;
}

void SlAudio_Wwise::StopAll(unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		AK::SoundEngine::StopAll(SlAudio_Wwise_GameObject(gameObject));
	}
}

// a playing sound stopped, faded out linearly over the time (ms)
void SlAudio_Wwise::StopPlayingID(unsigned int playingId, int fadeMs)
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		AK::SoundEngine::StopPlayingID(playingId, fadeMs, AkCurveInterpolation_Linear);
	}
}

bool SlAudio_Wwise::SetListenerPipeLine(unsigned int listener, bool audio, bool feedback)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetListenerPipeline(listener, audio, feedback) == AK_Success;
}

bool SlAudio_Wwise::SetActiveListeners(unsigned int gameObject, unsigned int listenerMask)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetActiveListeners(SlAudio_Wwise_GameObject(gameObject), listenerMask) == AK_Success;
}

// the game's speaker volumes (a 7.1 set: front left/right, centre, rear left/right, two extra,
// LFE) as Wwise's 5.1 ones
bool SlAudio_Wwise::SetListenerSpatialization(unsigned int listener, bool spatialized, SpeakerVolumes* volumesIn)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AkSpeakerVolumes volumes;
	if (volumesIn != 0)
	{
		volumes.fFrontLeft = volumesIn->m_frontLeft;
		volumes.fFrontRight = volumesIn->m_frontRight;
		volumes.fCenter = volumesIn->m_centre;
		volumes.fRearLeft = volumesIn->m_rearLeft;
		volumes.fRearRight = volumesIn->m_rearRight;
		volumes.fLfe = volumesIn->m_lfe;
	}
	return AK::SoundEngine::SetListenerSpatialization(listener, spatialized, volumesIn != 0 ? &volumes : 0) == AK_Success;
}

bool SlAudio_Wwise::SetSwitch(unsigned int group, unsigned int state, unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetSwitch(static_cast<AkSwitchGroupID>(group), static_cast<AkSwitchStateID>(state), SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

bool SlAudio_Wwise::SetState(unsigned int group, unsigned int state)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetState(static_cast<AkStateGroupID>(group), static_cast<AkStateID>(state)) == AK_Success;
}

bool SlAudio_Wwise::SetRTPCValue(unsigned int rtpc, float value, unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetRTPCValue(static_cast<AkRtpcID>(rtpc), value, SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

bool SlAudio_Wwise::SetRTPCValue(const char* rtpc, float value, unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetRTPCValue(rtpc, value, SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

bool SlAudio_Wwise::ResetRTPCValue(unsigned int rtpc, unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::ResetRTPCValue(static_cast<AkRtpcID>(rtpc), SlAudio_Wwise_GameObject(gameObject)) == AK_Success;
}

// SlAudio_Wwise's EnvironmentVal has the layout of the sound engine's AkAuxSendValue
bool SlAudio_Wwise::SetEnvironmentsValues(unsigned int gameObject, EnvironmentVal* values, unsigned int count)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetGameObjectAuxSendValues(SlAudio_Wwise_GameObject(gameObject), reinterpret_cast<AkAuxSendValue*>(values), count) == AK_Success;
}

// an aux bus's speaker volumes from the game's 7.1 set (as SetListenerSpatialization)
bool SlAudio_Wwise_SetAuxBusVolumes(unsigned long auxBus, const SpeakerVolumes* volumesIn)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AkSpeakerVolumes volumes;
	volumes.fFrontLeft = volumesIn->m_frontLeft;
	volumes.fFrontRight = volumesIn->m_frontRight;
	volumes.fCenter = volumesIn->m_centre;
	volumes.fRearLeft = volumesIn->m_rearLeft;
	volumes.fRearRight = volumesIn->m_rearRight;
	volumes.fLfe = volumesIn->m_lfe;
	return AK::SoundEngine::SetAuxBusVolumes(auxBus, volumes) == AK_Success;
}

bool SlAudio_Wwise::SetObjectObstructionAndOcclusion(unsigned int gameObject, unsigned int listener, float obstruction, float occlusion)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::SetObjectObstructionAndOcclusion(SlAudio_Wwise_GameObject(gameObject), listener, obstruction, occlusion) == AK_Success;
}

unsigned long SlAudio_Wwise::ResolveDialogueEvent(unsigned int eventID, unsigned int* arguments, unsigned int count, unsigned int playingID)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::DynamicDialogue::ResolveDialogueEvent(eventID, reinterpret_cast<AkArgumentValueID*>(arguments), count, playingID);
}

unsigned long SlAudio_Wwise::OpenDynamicSequence(unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::DynamicSequence::Open(SlAudio_Wwise_GameObject(gameObject), flags, SlAkCallBackFn, callBack);
}

unsigned long SlAudio_Wwise::OpenDynamicSequence(unsigned int gameObject)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::DynamicSequence::Open(SlAudio_Wwise_GameObject(gameObject));
}

bool SlAudio_Wwise::CloseDynamicSequence(unsigned int playingID)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::DynamicSequence::Close(playingID) == AK_Success;
}

bool SlAudio_Wwise::PlayDynamicSequence(unsigned int playingID)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::SoundEngine::DynamicSequence::Play(playingID) == AK_Success;
}

// The motion (rumble) device of a player's controller.
bool SlAudio_Wwise_AddPlayerMotionDevice(int controller)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return AK::MotionEngine::AddPlayerMotionDevice(static_cast<AkUInt8>(controller), AKCOMPANYID_AUDIOKINETIC, AKMOTIONDEVICEID_RUMBLE) == AK_Success;
}

bool SlAudio_Wwise_RemovePlayerMotionDevice(int controller)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AK::MotionEngine::RemovePlayerMotionDevice(static_cast<AkUInt8>(controller), AKCOMPANYID_AUDIOKINETIC, AKMOTIONDEVICEID_RUMBLE);
	return true;
}

bool SlAudio_Wwise_SetMotionPlayerListener(int controller, int listener)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AK::MotionEngine::SetPlayerListener(static_cast<AkUInt8>(controller), static_cast<AkUInt8>(listener));
	return true;
}

bool SlAudio_Wwise_SetMotionPlayerVolume(int controller, float volume)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AK::MotionEngine::SetPlayerVolume(static_cast<AkUInt8>(controller), volume);
	return true;
}

// the stream manager's language: the name widened on the stack
void SlAudio_Wwise::SetStreamManagerLanguageDirectory(const char* language)
{
	const int length = static_cast<int>(strlen(language)) + 1;
	wchar_t* const wide = static_cast<wchar_t*>(_alloca(length * sizeof(wchar_t)));
	MultiByteToWideChar(CP_ACP, 0, language, -1, wide, length);
	AK::StreamMgr::SetCurrentLanguage(wide);
}

unsigned long SlAudio_Wwise::GetIDFromString(const char* name)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::GetIDFromString(name);
}

unsigned long SlAudio_Wwise::GetEventIDFromPlayingID(unsigned int playingID)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return 0;
	}
	return AK::SoundEngine::Query::GetEventIDFromPlayingID(playingID);
}

// the playing ids of a game object: with ids 0 only the count is asked for
bool SlAudio_Wwise::GetPlayingIDsFromGameObject(unsigned int gameObject, unsigned int& count, unsigned int* playingIDs)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AkUInt32 found = count;
	if (AK::SoundEngine::Query::GetPlayingIDsFromGameObject(SlAudio_Wwise_GameObject(gameObject), found, reinterpret_cast<AkPlayingID*>(playingIDs)) == AK_Success)
	{
		count = found;
		return true;
	}
	return false;
}

void SlAudio_Wwise::Update()
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		AK::SoundEngine::RenderAudio();
	}
}

// a listener position {front, top, position} from a matrix
static void SlAudio_Wwise_MatrixToListenerPosition(const SlSimdMath::SlMatrix4& matrix, AkListenerPosition* listenerPosition)
{
	listenerPosition->Position.X = matrix.row[3].X();
	listenerPosition->Position.Y = matrix.row[3].Y();
	listenerPosition->Position.Z = g_SlAudio_Wwise_LeftHanded == 0 ? matrix.row[3].Z() * -1.0f : matrix.row[3].Z();
	listenerPosition->OrientationFront.X = matrix.row[2].X();
	listenerPosition->OrientationFront.Y = matrix.row[2].Y();
	listenerPosition->OrientationFront.Z = g_SlAudio_Wwise_LeftHanded == 0 ? matrix.row[2].Z() * -1.0f : matrix.row[2].Z();
	listenerPosition->OrientationTop.X = matrix.row[1].X();
	listenerPosition->OrientationTop.Y = matrix.row[1].Y();
	listenerPosition->OrientationTop.Z = g_SlAudio_Wwise_LeftHanded == 0 ? matrix.row[1].Z() * -1.0f : matrix.row[1].Z();
}

unsigned int SlAudio_Wwise_AudioUpdateThread(void*)
{
	while (SlAudio_Wwise::ms_bExitThread == 0)
	{
		AK::SoundEngine::RenderAudio();
		SlAudio_Wwise::ms_IOHookAsync.PurgeDeleteQueue();
		SlAudio_Wwise::ms_AudioUpdateThreadGate.Wait();
	}
	g_SlAudio_Wwise_RenderLock.Signal();
	return 0;
}

// wakes the audio thread
void SlAudio_Wwise::FlushSystem()
{
	if (SlAudio_Wwise::ms_DisableAudio != 1)
	{
		ms_AudioUpdateThreadGate.Signal();
	}
}

bool SlAudio_Wwise::PrepareBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	bankID = AK::SoundEngine::GetIDFromString(name);
	return AK::SoundEngine::PrepareBank(AK::SoundEngine::Preparation_Load, name, SlAkBankCallBackFn, callBack,
		AK::SoundEngine::AkBankContent_StructureOnly) == AK_Success;
}

bool SlAudio_Wwise::UnPrepareBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	bankID = AK::SoundEngine::GetIDFromString(name);
	return AK::SoundEngine::PrepareBank(AK::SoundEngine::Preparation_Unload, name, SlAkBankCallBackFn, callBack,
		AK::SoundEngine::AkBankContent_StructureOnly) == AK_Success;
}

// a sound position from the matrix's position and forward rows
bool SlAudio_Wwise::SetGameObjPosition(unsigned int gameObject, const SlSimdMath::SlMatrix4& matrix, unsigned int listenerMask)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AkSoundPosition position;
	position.Position.X = matrix.row[3].X();
	position.Position.Y = matrix.row[3].Y();
	position.Position.Z = g_SlAudio_Wwise_LeftHanded == 0 ? matrix.row[3].Z() * -1.0f : matrix.row[3].Z();
	position.Orientation.X = matrix.row[2].X();
	position.Orientation.Y = matrix.row[2].Y();
	position.Orientation.Z = g_SlAudio_Wwise_LeftHanded == 0 ? matrix.row[2].Z() * -1.0f : matrix.row[2].Z();
	return AK::SoundEngine::SetPosition(SlAudio_Wwise_GameObject(gameObject), position, listenerMask) == AK_Success;
}

bool SlAudio_Wwise::SetGameObjControllerMask(unsigned int, unsigned int)
{
	return SlAudio_Wwise::ms_DisableAudio != 1;
}

bool SlAudio_Wwise::SetListenersPosition(const SlSimdMath::SlMatrix4& matrix, unsigned int listener)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AkListenerPosition position;
	SlAudio_Wwise_MatrixToListenerPosition(matrix, &position);
	return AK::SoundEngine::SetListenerPosition(position, listener) == AK_Success;
}

// SetBasePath / SetLanuageDirectory: the path goes to both hooks' file locations.
void SlAudio_Wwise::SetBasePath(const SlStringT<char>& path)
{
	if (ms_DisableAudio != 1)
	{
		ms_IOHookAsync.m_location.SetBasePath(path.AsChar());
		g_SlAudio_Wwise_ms_IOHookBlocking.m_location.SetBasePath(path.AsChar());
	}
}

void SlAudio_Wwise::SetLanuageDirectory(const SlStringT<char>& directory)
{
	if (ms_DisableAudio != 1)
	{
		ms_IOHookAsync.m_location.SetLanguageDir(directory.AsChar());
		g_SlAudio_Wwise_ms_IOHookBlocking.m_location.SetLanguageDir(directory.AsChar());
	}
}

SlAudio_WwiseInitParams::SlAudio_WwiseInitParams()
{
	AkInitSettings init;
	AK::SoundEngine::GetDefaultInitSettings(init);
	m_maxNumPaths = init.uMaxNumPaths;
	m_defaultPoolSize = init.uDefaultPoolSize;
	m_maxNumPools = 20;
	m_prepareEventMemoryPoolID = init.uPrepareEventMemoryPoolID;
	m_enableGameSyncPreparation = init.bEnableGameSyncPreparation;
	m_defaultPoolRatioThreshold = static_cast<unsigned int>(init.fDefaultPoolRatioThreshold);
	AkDeviceSettings device;
	AK::StreamMgr::GetDefaultDeviceSettings(device);
	m_ioMemorySize = device.uIOMemorySize;
	m_targetAutoStmBufferLength = device.fTargetAutoStmBufferLength;
	m_ioMemoryAlignment = device.uIOMemoryAlignment;
	m_maxCacheRatio = device.fMaxCacheRatio;
	m_granularity = device.uGranularity;
	m_schedulerTypeFlags = device.uSchedulerTypeFlags;
	m_audioThreadPriority = 0;
	m_audioThreadAffinity = 1;
	m_maxConcurrentIO = device.uMaxConcurrentIO;
	m_basePath.Sprintf("Data\\Audio\\");
}

bool SlAudio_Wwise::Init(const SlAudio_WwiseInitParams& params)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		SlDebugPrintfNoLevel("\n SlAudio_Wwise: Is Disables \n ");
		return false;
	}
	if (params.m_pAllocHook == 0 && params.m_pFreeHook == 0)
	{
		return false;
	}
	if (!SlAudio_Wwise_SetMemoryHooks_Platform(&params))
	{
		return false;
	}
	SlDebugPrintfNoLevel("\n SlAudio_Wwise: platform init successful \n ");
	AkMemSettings memory;
	memory.uMaxNumPools = params.m_maxNumPools;
	if (AK::MemoryMgr::Init(&memory) != AK_Success)
	{
		return false;
	}
	SlDebugPrintfNoLevel("SlAudio_Wwise: memory manager init successful \n ");
	AkStreamMgrSettings streams;
	AK::StreamMgr::GetDefaultSettings(streams);
	if (AK::StreamMgr::Create(streams) == 0)
	{
		return false;
	}
	SlDebugPrintfNoLevel("SlAudio_Wwise: stream manager init successful \n ");
	AkDeviceSettings device;
	SlAudio_Wwise_InitAkDeviceSettings(&params, &device);
	device.uSchedulerTypeFlags = AK_SCHEDULER_DEFERRED_LINED_UP;
	if (ms_IOHookAsync.Init(device) != AK_Success)
	{
		return false;
	}
	SlDebugPrintfNoLevel("SlAudio_Wwise: IO Hook init successful \n ");
	SlAudio_Wwise_InitSoundEngine_Platform(&params);
	AkMusicSettings music;
	AK::MusicEngine::GetDefaultInitSettings(music);
	if (AK::MusicEngine::Init(&music) != AK_Success)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise: Could not initialize the Music Engine.");
		return false;
	}
	SlDebugPrintfNoLevel("SlAudio_Wwise: music engine init successful \n ");
	SlAudio_Wwise_RegisterPlugins();
	ms_AudioUpdateThreadGate.Create();
	g_SlAudio_Wwise_RenderLock.Create(1, 0);
	SlThreadCreationParams creation = { &SlAudio_Wwise_AudioUpdateThread, 0, 0, "AudioUpdateThread", -99999, 0x80000000 };
	if (params.m_audioThreadAffinity != 0x80000000)
	{
		creation.m_affinity = params.m_audioThreadAffinity;
	}
	if (params.m_audioThreadPriority != -99999)
	{
		creation.m_priority = params.m_audioThreadPriority;
	}
	ms_AudioUpdateThread.Start(creation);
	g_SlAudio_Wwise_Started = 1;
	return true;
}

// A dynamic sequence's playlist gets a new item for a node: no delay, no custom data, no external
// sources.
bool SlAudio_Wwise::DynamicPlayListEnqueue(unsigned int playingID, unsigned int nodeID)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	AK::SoundEngine::DynamicSequence::Playlist* const playlist = AK::SoundEngine::DynamicSequence::LockPlaylist(playingID);
	if (playlist == 0)
	{
		return false;
	}
	playlist->Enqueue(nodeID);
	return AK::SoundEngine::DynamicSequence::UnlockPlaylist(playingID) == AK_Success;
}

void SlAudio_Wwise::Shutdown()
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return;
	}
	ms_bExitThread = 1;
	ms_AudioUpdateThreadGate.Signal();
	g_SlAudio_Wwise_RenderLock.Wait();
	ms_AudioUpdateThread.Wait(-1);
	AK::MusicEngine::Term();
	if (AK::SoundEngine::IsInitialized())
	{
		AK::SoundEngine::Term();
	}
	if (AK::IAkStreamMgr::Get() != 0)
	{
		ms_IOHookAsync.Term();
		AK::IAkStreamMgr::Get()->Destroy();
	}
	if (AK::MemoryMgr::IsInitialized())
	{
		AK::MemoryMgr::Term();
	}
}

bool SlAudio_Wwise::UnloadAllFilePackages()
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	return ms_IOHookAsync.UnloadAllFilePackages() == AK_Success;
}

// File packages go to the streamed files' I/O object (a narrow name becomes a wide one).

bool SlAudio_Wwise::LoadFilePackage(const char* name, unsigned int& packageID, int pool)
{
	if (SlAudio_Wwise::ms_DisableAudio == 1)
	{
		return false;
	}
	const int length = static_cast<int>(strlen(name)) + 1;
	wchar_t* const wide = static_cast<wchar_t*>(_alloca(length * sizeof(wchar_t)));
	MultiByteToWideChar(CP_ACP, 0, name, -1, wide, length);
	return ms_IOHookAsync.LoadFilePackage(wide, reinterpret_cast<AkUInt32&>(packageID), pool) == AK_Success;
}

// the type's SoundFrame list back to its start
void SlAudio_WwiseSoundFrame::ResetList(unsigned int type)
{
	switch (type)
	{
	case kType_Event: m_pSoundFrame->m_events.Reset(); break;
	case kType_DialogueEvent: m_pSoundFrame->m_dialogueEvents.Reset(); break;
	case kType_SoundObject: m_pSoundFrame->m_soundObjects.Reset(); break;
	case kType_StateGroup: m_pSoundFrame->m_stateGroups.Reset(); break;
	case kType_SwitchGroup: m_pSoundFrame->m_switchGroups.Reset(); break;
	case kType_GameParameter: m_pSoundFrame->m_gameParameters.Reset(); break;
	case kType_Trigger: m_pSoundFrame->m_triggers.Reset(); break;
	case kType_Argument: m_pSoundFrame->m_arguments.Reset(); break;
	case kType_AuxBus: m_pSoundFrame->m_auxBusses.Reset(); break;
	case kType_GameObject: m_pSoundFrame->m_gameObjects.Reset(); break;
	}
}

// the next object of the type's SoundFrame list (false at its end or for an unknown type)
bool SlAudio_WwiseSoundFrame::NextItem(unsigned int type, SlAudio_WwiseSoundFrameItem* item)
{
	switch (type)
	{
	case kType_Event: return m_pSoundFrame->m_events.Next(*item);
	case kType_DialogueEvent: return m_pSoundFrame->m_dialogueEvents.Next(*item);
	case kType_SoundObject: return m_pSoundFrame->m_soundObjects.Next(*item);
	case kType_StateGroup: return m_pSoundFrame->m_stateGroups.Next(*item);
	case kType_SwitchGroup: return m_pSoundFrame->m_switchGroups.Next(*item);
	case kType_GameParameter: return m_pSoundFrame->m_gameParameters.Next(*item);
	case kType_Trigger: return m_pSoundFrame->m_triggers.Next(*item);
	case kType_Argument: return m_pSoundFrame->m_arguments.Next(*item);
	case kType_AuxBus: return m_pSoundFrame->m_auxBusses.Next(*item);
	case kType_GameObject: return m_pSoundFrame->m_gameObjects.Next(*item);
	}
	return false;
}

#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlThreadGate.h"
#include "SlAudio_Wwise/PcDx9/SlAudio_WwiseInitParams_Platform.h"

class SlAudio_Wwise_AkIOHookBlocking_PackageFile;

class EnvironmentVal;
struct AkInitSettings;
class SlAudio_WwiseCallBackObject;
class SlAudio_WwiseInitParams;
class SlAudio_Wwise_AkIOHookAysnc_PackageFile;
class SlThread_Platform;
class SpeakerVolumes;
namespace SlSimdMath { class SlMatrix4; }

class SlAudio_Wwise
{
public:
	static SlThread_Platform ms_AudioUpdateThread;  // 0x00B0AF4C
	static int ms_DisableAudio;  // 0x00BC4A04
	static int ms_bExitThread;  // 0x00BC4A00
	static SlThreadGate ms_AudioUpdateThreadGate;  // 0x00B0AF64
	static SlAudio_Wwise_AkIOHookAysnc_PackageFile ms_IOHookAsync;  // 0x00BC4A10
	static bool LoadBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E390
	static bool UnLoadBank(const char* name, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E3D0
	static bool CancelBankCallBack(SlAudio_WwiseCallBackObject* callBack);  // 0x0057E400
	static bool RegisterGameObj(unsigned int gameObject);  // 0x0057E420
	static bool RegisterGameObj(unsigned int gameObject, const char* name);  // 0x0057E440
	static bool UnRegisterGameObj(unsigned int gameObject);  // 0x0057E470
	static bool SetGameObjAttenuationScale(unsigned int gameObject, float scale);  // 0x0057E490
	static unsigned long PostEvent(const char* eventName, unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E4C0
	static unsigned long PostEvent(unsigned int eventID, unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E500
	static bool PrepareEvents(unsigned int* events, unsigned int count, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E540
	static bool UnPrepareEvents(unsigned int* events, unsigned int count, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E580
	static void CancelEventCallBack(SlAudio_WwiseCallBackObject* callBack);  // 0x0057E5C0
	static void CancelEventCallBack(unsigned int playingID);  // 0x0057E5D0
	static int SeekOnEvent(unsigned int eventID, unsigned int gameObject, float percent, bool snapToMarker);  // 0x0057E5E0
	static int SeekOnEvent(unsigned int eventID, unsigned int gameObject, int position, bool snapToMarker);  // 0x0057E620
	static bool ClearPreparedEvents();  // 0x0057E650
	static void StopAll(unsigned int gameObject);  // 0x0057E670
	static void StopPlayingID(unsigned int playingId, int fadeMs);  // 0x0057E680
	static bool SetListenerPipeLine(unsigned int listener, bool audio, bool feedback);  // 0x0057E6A0
	static bool SetActiveListeners(unsigned int gameObject, unsigned int listenerMask);  // 0x0057E6D0
	static bool SetListenerSpatialization(unsigned int listener, bool spatialized, SpeakerVolumes* volumesIn);  // 0x0057E700
	static bool SetSwitch(unsigned int group, unsigned int state, unsigned int gameObject);  // 0x0057E790
	static bool SetState(unsigned int group, unsigned int state);  // 0x0057E7C0
	static bool SetRTPCValue(unsigned int rtpc, float value, unsigned int gameObject);  // 0x0057E7F0
	static bool SetRTPCValue(const char* rtpc, float value, unsigned int gameObject);  // 0x0057E830
	static bool ResetRTPCValue(unsigned int rtpc, unsigned int gameObject);  // 0x0057E870
	static bool SetEnvironmentsValues(unsigned int gameObject, EnvironmentVal* values, unsigned int count);  // 0x0057E8A0
	static bool SetObjectObstructionAndOcclusion(unsigned int gameObject, unsigned int listener, float obstruction, float occlusion);  // 0x0057E950
	static unsigned long ResolveDialogueEvent(unsigned int eventID, unsigned int* arguments, unsigned int count, unsigned int playingID);  // 0x0057E990
	static unsigned long OpenDynamicSequence(unsigned int gameObject, unsigned int flags, SlAudio_WwiseCallBackObject* callBack);  // 0x0057E9B0
	static unsigned long OpenDynamicSequence(unsigned int gameObject);  // 0x0057E9E0
	static bool CloseDynamicSequence(unsigned int playingID);  // 0x0057EA10
	static bool PlayDynamicSequence(unsigned int playingID);  // 0x0057EA30
	static void SetStreamManagerLanguageDirectory(const char* language);  // 0x0057EB20
	static unsigned long GetIDFromString(const char* name);  // 0x0057EB90
	static unsigned long GetEventIDFromPlayingID(unsigned int playingID);  // 0x0057EBB0
	static bool GetPlayingIDsFromGameObject(unsigned int gameObject, unsigned int& count, unsigned int* playingIDs);  // 0x0057EBD0
	static void FlushSystem();  // 0x0057EC20
	static void Update();  // 0x0057EE00
	static bool PrepareBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack);  // 0x0057EE20
	static bool UnPrepareBank(const char* name, unsigned int& bankID, SlAudio_WwiseCallBackObject* callBack);  // 0x0057EE60
	static bool SetGameObjPosition(unsigned int gameObject, const SlSimdMath::SlMatrix4& matrix, unsigned int listenerMask);  // 0x0057EEA0
	static bool SetGameObjControllerMask(unsigned int, unsigned int);  // 0x0057EF50
	static bool SetListenersPosition(const SlSimdMath::SlMatrix4& matrix, unsigned int listener);  // 0x0057EF60
	static void SetBasePath(const SlStringT<char>& path);  // 0x0057EFC0
	static void SetLanuageDirectory(const SlStringT<char>& directory);  // 0x0057F010
	static bool Init(const SlAudio_WwiseInitParams& params);  // 0x0057F4E0
	static bool DynamicPlayListEnqueue(unsigned int playingID, unsigned int nodeID);  // 0x0057FE70
	static void Shutdown();  // 0x00580530
	static bool UnloadAllFilePackages();  // 0x00580620
	static bool LoadFilePackage(const char* name, unsigned int& packageID, int pool);  // 0x005807C0
	static SlAudio_Wwise_AkIOHookBlocking_PackageFile ms_IOHookBlock;  // 0x00BC4A78
	static int ms_bMirrorAudio;  // 0x00BC4A08
};

void SlAudio_Wwise_RegisterPlugins();  // 0x0057E010
bool SlAudio_Wwise_SetAuxBusVolumes(unsigned long auxBus, const SpeakerVolumes* volumesIn);  // 0x0057E8D0
bool SlAudio_Wwise_AddPlayerMotionDevice(int controller);  // 0x0057EA60
bool SlAudio_Wwise_RemovePlayerMotionDevice(int controller);  // 0x0057EA90
bool SlAudio_Wwise_SetMotionPlayerListener(int controller, int listener);  // 0x0057EAC0
bool SlAudio_Wwise_SetMotionPlayerVolume(int controller, float volume);  // 0x0057EAF0

void SlAudio_Wwise_InitAkSettings(const SlAudio_WwiseInitParams* params, AkInitSettings* settings);  // 0x0057E2F0

class SlAudio_WwiseInitParams : public SlAudio_WwiseInitParams_Platform
{
public:
	SlAudio_WwiseInitParams();  // 0x0057F3B0

	unsigned int m_maxNumPools; // +0x30
	unsigned int m_maxNumPaths; // +0x34
	unsigned int m_defaultPoolSize; // +0x38
	unsigned int m_defaultPoolRatioThreshold; // +0x3C
	unsigned int m_prepareEventMemoryPoolID; // +0x40
	bool m_enableGameSyncPreparation; // +0x44
	unsigned int m_ioMemorySize; // +0x48
	unsigned int m_ioMemoryAlignment; // +0x4C
	unsigned int m_granularity; // +0x50
	unsigned int m_schedulerTypeFlags; // +0x54
	int m_audioThreadPriority; // +0x58
	unsigned int m_audioThreadAffinity; // +0x5C
	float m_targetAutoStmBufferLength; // +0x60
	unsigned int m_maxConcurrentIO; // +0x64
	float m_maxCacheRatio; // +0x68
	SlStringT<char> m_basePath; // +0x6C
};

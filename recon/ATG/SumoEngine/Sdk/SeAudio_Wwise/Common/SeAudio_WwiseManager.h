#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "MusicObjectCallBack.h"
#include "SlCore/Common/SlMutex.h"
#include <vector>
#include "SeAudio_WwiseEventList.h"
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"

class SeAudio_WwiseManager;

class SoundManagerCallBack : public SlAudio_WwiseCallBackObject
{
public:
	SoundManagerCallBack() : m_pManager(0) {}
	virtual void OnCallBack(unsigned int request, int type, unsigned int*, float* values);  // 0x004FEFA0

	SeAudio_WwiseManager* m_pManager; // +0x4
};

#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeAudio_Wwise_Environment_InstanceNode;
class SeAudio_Wwise_Environment_Object;
class SeAudio_Wwise_Listener_InstanceNode;
class SeAudio_Wwise_SoundBank_InstanceNode;
class SeDefinitionNode;
class SeGraphNode;
class SeInstanceTransformNode;
class SeMenu;
class SeMessageBase;

class SeAudio_WwiseManager : public SeManagerBase
{
public:
	// Guessed: the names. The Init bank, in m_initState (LoadInitSoundBank starts it, the callback object hears the end).
	enum { kInit_None = 0, kInit_Loading = 1, kInit_Loaded = 2 };
	// Guessed: the names. The load-at-start banks, in m_initBankLoaded (UpdateBankLoading).
	enum
	{
		kBanks_None = 0,
		kBanks_LoadRequested = 1,
		kBanks_UnloadRequested = 2,
		kBanks_Unloading = 3,
		kBanks_Loading = 4,
		kBanks_Ready = 5,
	};
	SE_RTTI* GetSE_RTTI() const;  // 0x004F4FB0
	SeManagerBase* GetManager() const;  // 0x004F4FC0
	int GetManagerListVisible();  // 0x004F4FE0
	unsigned int GetMetaFileSerialise() const;  // 0x004F4FF0
	void SetMetaFileSerialise(unsigned int serialise);  // 0x004F5000
	int OnStartBanksReady();  // 0x004F3EC0
	void UpdateBankLoading();  // 0x004F40D0
	void RemoveMusicObject(MusicObjectCallBack* object);  // 0x004F4210
	virtual void OnUpdate() override;  // 0x004F4580
	SE_RTTI* GetSE_RTTIPtr() const;
	static SeAudio_WwiseManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E4
	static SE_RTTI m_SE_RTTI;  // 0x00E9BD60
	SeOnGameResult OnGameStart(unsigned int flags);  // 0x00689AB0 folded into RaceApp_FrontEndManager::OnGameStart on PC (vtable slot 14)
	void OnClose();  // 0x004F3BB0
	void UpdateEventPicker(SeDefinitionNode* definition);  // 0x004F3BC0
	SeOnGameResult OnGameStop(unsigned int type);  // 0x004F3BF0
	int Play2DSound(unsigned int eventId, unsigned int callbacks, unsigned int slot);  // 0x004F3C30
	void Set2DParameter(unsigned int parameter, float value, unsigned int slot);  // 0x004F3C90
	unsigned int Play2DSound(const char* name, unsigned int a, unsigned int b);  // 0x004F3CD0
	int Is2DSoundPlaying(unsigned int playingId, unsigned int channel);  // 0x004F3D00
	unsigned int GetNumPlayingOnChannel(int channel);  // 0x004F3DA0
	int OnOpen();  // 0x004F3DF0
	int OnReset();  // 0x004F3E10
	void LoadOnStartSoundBanks();  // 0x004F3E40
	void UnLoadOnStartSoundBanks();  // 0x004F3E80
	SeAudio_Wwise_SoundBank_InstanceNode* FindGameBank(const SlStringT<char>& name);  // 0x004F3F10
	void AddEnvironmentSubscriber(SeInstanceTransformNode* node);  // 0x004F3F70
	void RemoveEnvironmentSubscriber(SeInstanceTransformNode* node);  // 0x004F3FB0
	static unsigned int GetObjectId(SeNodeBase* node);  // 0x004F3FF0
	static SeAudio_Wwise_Environment_Object* GetEnvironmentObject(SeNodeBase* node);  // 0x004F4070
	void AddBank(SeAudio_Wwise_SoundBank_InstanceNode* bank);  // 0x004F4130
	void RemoveBank(SeAudio_Wwise_SoundBank_InstanceNode* bank);  // 0x004F4160
	void AddMusicObject(MusicObjectCallBack* object);  // 0x004F41D0
	void OnDeleteObjects();  // 0x004F4450
	void LoadInitSoundBank();  // 0x004F45A0
	void RemoveFromWorld(SePtr<SeGraphNode> node);  // 0x004F4600
	SeAudio_Wwise_SoundBank_InstanceNode* FindOrCreateBank(const SlStringT<char>& name);  // 0x004F4670
	SeAudio_Wwise_SoundBank_InstanceNode* LoadGameBank(const SlStringT<char>& name);  // 0x004F48F0
	SeAudio_Wwise_SoundBank_InstanceNode* PrepareGameBank(const SlStringT<char>& name);  // 0x004F4920
	SeAudio_WwiseManager();  // 0x004F4A50
	~SeAudio_WwiseManager();  // 0x004F5010
	void AddToWorld(SePtr<SeGraphNode> node);  // 0x004F5410
	void SendAudioEventMessage(int kind, int value);  // 0x004F54E0
	SePtr<SeAudio_Wwise_Listener_InstanceNode> CreateListener(unsigned int index);  // 0x004F5600
	void CreateAudioObjects();  // 0x004F58F0
	void OnTrigger();  // 0x004F5BA0
	void OnMessage(SeMessageBase* message);  // 0x004F5C30
	void StopAllSounds(unsigned int keepChannels);  // 0x004F5CD0
	void SetActiveListeners(unsigned int listeners);  // 0x004F5E80
	SePtr<SeNodeBase> GetListener(unsigned int index);  // 0x004F5F80
	void OnPostManagersInitialised();  // 0x004F61A0
	SeAudio_Wwise_SoundBank_InstanceNode* UnLoadGameBank(const SlStringT<char>& name);  // 0x004F62A0
	SeAudio_Wwise_SoundBank_InstanceNode* UnPrepareGameBank(const SlStringT<char>& name);  // 0x004F6380
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F63D0
	int OnCreatedObjectFromFile();  // 0x004F66C0
	static void DestroyEventLists(SeAudio_WwiseManager* manager);  // 0x004FEDD0

	SlAudio_WwiseCallBackObject* m_pCallbackObject; // +0xD0
	SeAudio_WwiseSoundFrame* m_pFrame; // +0xD4
	int m_initState; // +0xD8
	unsigned int m_initBankRequest; // +0xDC
	int m_initBankLoaded; // +0xE0
	Se_TPointerArray<SeAudio_Wwise_SoundBank_InstanceNode> m_banks; // +0xE4
	SePtr<SeNodeBase> m_gameBankDefinition; // +0xFC
	Se_TRefCountPtrArray<SeNodeBase> m_gameBanks; // +0x104
	char m_unknown110[0x4];
	int m_2DInUse[13]; // +0x114
	unsigned int m_2DObjects[13]; // +0x148
	SePtr<SeDefinitionNode> m_pListenerDefinition; // +0x17C
	Se_TPointerArray<SeAudio_Wwise_Environment_InstanceNode> m_environments; // +0x184
	SeAudio_WwiseEventLists* m_pLists; // +0x19C
	Se_TPointerArray<MusicObjectCallBack> m_musicObjects; // +0x1A0
	int m_enabled; // +0x1B8
	int m_allowRetrigger; // +0x1BC

	// Not in the original: Wwise's threads take banks out (an unloaded bank's callback) and tell the music objects.
	// The banks' lock is held for the list alone; the music objects' covers the calls too, so that an object taken
	// out can be deleted.
	SlMutex m_banksLock;
	SlMutex m_musicLock;
	void CopyBanks(std::vector<SeAudio_Wwise_SoundBank_InstanceNode*>& banks);
};

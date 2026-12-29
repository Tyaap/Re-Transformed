#include "SeCore/Common/SeTickRate.h"
#include "SeAudio_WwiseManager.h"
#include "SeAudio_Wwise_Environment_Node.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeGameResult.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeAudio_Wwise_Event_Node.h"
#include "SeAudio_Event_ParamControl.h"
#include "SlCore/Common/SlStringT.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtrBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SeCore/Common/SeAttribute.h"
#include "SeAudio_WwiseEventList.h"
#include "SeAudio_Wwise_SoundBank_Node.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeAudio_Wwise_Listener_Node.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeAudio_Wwise_Attributes.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlString.h"
#include "SeAudio_Wwise/PcDx9/SeAudio_WwiseManager_Platform.h"
#include <windows.h>
#include <new>
#include <malloc.h>
#include <stdio.h>

void SeAudio_WwiseManager_UpdateEventPicker(SeAudio_WwiseManager* manager, SeDefinitionNode* definition);  // 0x004FEE30

namespace
{
	const unsigned int kNum2DParameters = 13;
	const unsigned int kAllObjects = 0xFFFFFFFF;

	const unsigned int kNum2DChannels = 13;

	// Guessed: the names.
	enum
	{
		kCallBack_BankLoaded = 1,
		kCallBack_BankFailed = 2
	};
}

SeAudio_WwiseManager* SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E4

void SeAudio_WwiseManager::OnClose()
{
	SlAudio_Wwise::Shutdown();
}

void SeAudio_WwiseManager::UpdateEventPicker(SeDefinitionNode* definition)
{
	SeAudio_WwiseManager_UpdateEventPicker(this, definition);
}

SeOnGameResult SeAudio_WwiseManager::OnGameStop(unsigned int type)
{
	SeOnGameResult result = SeManagerBase::OnGameStop(type);
	if (type == 0)
	{
		SlAudio_Wwise::CancelEventCallBack(m_pCallbackObject);
		SlAudio_Wwise::StopAll(kAllObjects);
	}
	return result;
}

void SeAudio_WwiseManager::Set2DParameter(unsigned int parameter, float value, unsigned int slot)
{
	if (slot >= kNum2DParameters || m_2DInUse[slot] == 0)
	{
		return;
	}
	SlAudio_Wwise::SetRTPCValue(parameter, value, m_2DObjects[slot]);
}

unsigned int SeAudio_WwiseManager::Play2DSound(const char* name, unsigned int a, unsigned int b)
{
	return static_cast<unsigned int>(Play2DSound(static_cast<unsigned int>(SlAudio_Wwise::GetIDFromString(name)), a, b));
}

// Whether the channel's game object plays that id.
int SeAudio_WwiseManager::Is2DSoundPlaying(unsigned int playingId, unsigned int channel)
{
	if (m_2DInUse[channel] == 0)
	{
		return 0;
	}
	int playing = 0;
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_2DObjects[channel], count, 0);
	if (count != 0)
	{
		unsigned int* const ids = static_cast<unsigned int*>(_alloca(count * sizeof(unsigned int)));
		SlAudio_Wwise::GetPlayingIDsFromGameObject(m_2DObjects[channel], count, ids);
		for (unsigned int i = 0; i < count; ++i)
		{
			if (ids[i] == playingId)
			{
				playing = 1;
			}
		}
	}
	return playing;
}

// how many events play on a 2D channel's game object (0 while the channel
// is not in use).
unsigned int SeAudio_WwiseManager::GetNumPlayingOnChannel(int channel)
{
	if (m_2DInUse[channel] == 0)
	{
		return 0;
	}
	unsigned int count = 0;
	SlAudio_Wwise::GetPlayingIDsFromGameObject(m_2DObjects[channel], count, 0);
	return count;
}

int SeAudio_WwiseManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeAudio_Wwise_QueueRenderTask();
	return 1;
}

// 0x00689AB0
SeOnGameResult SeAudio_WwiseManager::OnGameStart(unsigned int flags)
{
	return SeManagerBase::OnGameStart(flags);
}

int SeAudio_WwiseManager::OnReset()
{
	const int result = SeManagerBase::OnReset();
	SlAudio_Wwise::CancelEventCallBack(m_pCallbackObject);
	SlAudio_Wwise::StopAll(kAllObjects);
	const SlMutexLock lock(m_musicLock);
	m_musicObjects.m_count = 0;
	return result;
}

// The banks flagged to load at start (bank flag 4) among the manager's banks are loaded (state 4:
// loading) or unloaded (state 2: unload requested) together.
void SeAudio_WwiseManager::LoadOnStartSoundBanks()
{
	std::vector<SeAudio_Wwise_SoundBank_InstanceNode*> banks;
	CopyBanks(banks);
	for (unsigned int i = 0; i < banks.size(); ++i)
	{
		SeAudio_Wwise_SoundBank_InstanceNode* const bank = banks[i];
		if ((static_cast<unsigned char>(bank->m_bankFlags) & SeAudio_Wwise_SoundBank_InstanceNode::kBankFlag_LoadOnStart) != 0)
		{
			bank->Load();
		}
	}
	m_initBankLoaded = kBanks_Loading;
}

void SeAudio_WwiseManager::UnLoadOnStartSoundBanks()
{
	std::vector<SeAudio_Wwise_SoundBank_InstanceNode*> banks;
	CopyBanks(banks);
	for (unsigned int i = 0; i < banks.size(); ++i)
	{
		SeAudio_Wwise_SoundBank_InstanceNode* const bank = banks[i];
		if ((static_cast<unsigned char>(bank->m_bankFlags) & SeAudio_Wwise_SoundBank_InstanceNode::kBankFlag_LoadOnStart) != 0)
		{
			bank->UnLoad();
		}
	}
	m_initBankLoaded = kBanks_UnloadRequested;
}

// whether every load-at-start bank has finished loading (or unloading)
int SeAudio_WwiseManager::OnStartBanksReady()
{
	std::vector<SeAudio_Wwise_SoundBank_InstanceNode*> banks;
	CopyBanks(banks);
	for (unsigned int i = 0; i < banks.size(); ++i)
	{
		SeAudio_Wwise_SoundBank_InstanceNode* const bank = banks[i];
		if ((static_cast<unsigned char>(bank->m_bankFlags) & SeAudio_Wwise_SoundBank_InstanceNode::kBankFlag_LoadOnStart) != 0 && bank->IsReady() == 0)
		{
			return 0;
		}
	}
	return 1;
}

SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::FindGameBank(const SlStringT<char>& name)
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_gameBanks.m_count, 0)); ++i)
	{
		SeAudio_Wwise_SoundBank_InstanceNode* const bank = static_cast<SeAudio_Wwise_SoundBank_InstanceNode*>(m_gameBanks.m_items[i]);
		if (bank->m_bankName == name)
		{
			return bank;
		}
	}
	return 0;
}

void SeAudio_WwiseManager::AddEnvironmentSubscriber(SeInstanceTransformNode* node)
{
	for (unsigned int i = 0; i < m_environments.GetSize(); ++i)
	{
		SeAudio_Wwise_Environment_InstanceNode* const environment = m_environments[i];
		if (environment != 0)
		{
			environment->AddPatron(node);
		}
	}
}

void SeAudio_WwiseManager::RemoveEnvironmentSubscriber(SeInstanceTransformNode* node)
{
	for (unsigned int i = 0; i < m_environments.GetSize(); ++i)
	{
		SeAudio_Wwise_Environment_InstanceNode* const environment = m_environments[i];
		if (environment != 0)
		{
			environment->RemovePatron(node);
		}
	}
}

int SeAudio_WwiseManager::Play2DSound(unsigned int eventId, unsigned int callbacks, unsigned int slot)
{
	if (slot < kNum2DParameters && m_2DInUse[slot] != 0)
	{
		if (callbacks != 0)
		{
			return static_cast<int>(SlAudio_Wwise::PostEvent(eventId, m_2DObjects[slot], 0xFF00, m_pCallbackObject));
		}
		return static_cast<int>(SlAudio_Wwise::PostEvent(eventId, m_2DObjects[slot], 0, 0));
	}
	return 0;
}

// the Wwise game object of an event or parameter control instance (0 when it has none)
unsigned int SeAudio_WwiseManager::GetObjectId(SeNodeBase* node)
{
	if (node == 0)
	{
		return 0;
	}
	if (SeApp::ms_pSingleton->RTTIDerivesFrom(*node->GetSE_RTTIPtr(), SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI) != 0)
	{
		const SeAudio_Wwise_Event_InstanceNode* const event = static_cast<SeAudio_Wwise_Event_InstanceNode*>(node);
		if (event->m_registered != 0)
		{
			return event->m_gameObject;
		}
	}
	else if (SeApp::ms_pSingleton->RTTIDerivesFrom(*node->GetSE_RTTIPtr(), SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI) != 0)
	{
		const SeAudio_Wwise_ParamControl_InstanceNode* const control = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(node);
		if (control->m_registered != 0)
		{
			return control->m_gameObject;
		}
	}
	return 0;
}

// the environment object of an event or parameter control instance (none for another node)
SeAudio_Wwise_Environment_Object* SeAudio_WwiseManager::GetEnvironmentObject(SeNodeBase* node)
{
	if (node != 0)
	{
		if (SeApp::ms_pSingleton->RTTIDerivesFrom(*node->GetSE_RTTIPtr(), SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI) != 0)
		{
			return static_cast<SeAudio_Wwise_Event_InstanceNode*>(node)->m_pEnvironment;
		}
		if (SeApp::ms_pSingleton->RTTIDerivesFrom(*node->GetSE_RTTIPtr(), SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI) != 0)
		{
			return static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(node)->m_pEnvironment;
		}
	}
	return 0;
}

// The load-at-start banks' state: a requested load (1) or unload (2) is started (4: loading,
// 3: unloading), and once every such bank is ready the state is 5 (done).
void SeAudio_WwiseManager::UpdateBankLoading()
{
	if (m_initBankLoaded == kBanks_LoadRequested)
	{
		LoadOnStartSoundBanks();
		m_initBankLoaded = kBanks_Loading;
	}
	if (m_initBankLoaded == kBanks_UnloadRequested)
	{
		UnLoadOnStartSoundBanks();
		m_initBankLoaded = kBanks_Unloading;
	}
	if ((m_initBankLoaded == kBanks_Loading || m_initBankLoaded == kBanks_Unloading) && OnStartBanksReady() != 0)
	{
		m_initBankLoaded = kBanks_Ready;
	}
}

// a sound bank added to the manager's banks
void SeAudio_WwiseManager::AddBank(SeAudio_Wwise_SoundBank_InstanceNode* bank)
{
	const SlMutexLock lock(m_banksLock);
	m_banks.Add(bank);
}

void SeAudio_WwiseManager::CopyBanks(std::vector<SeAudio_Wwise_SoundBank_InstanceNode*>& banks)
{
	const SlMutexLock lock(m_banksLock);
	for (unsigned int i = 0; i < m_banks.GetSize(); ++i)
	{
		banks.push_back(m_banks[i]);
	}
}

// A music object (the game audio manager's GameMusicCB) joins the objects told about Wwise's
// music callbacks (markers, beats, bars).
void SeAudio_WwiseManager::AddMusicObject(MusicObjectCallBack* object)
{
	if (object == 0)
	{
		return;
	}
	const SlMutexLock lock(m_musicLock);
	m_musicObjects.Add(object);
}

// The last object takes the place of the one going.
void SeAudio_WwiseManager::RemoveMusicObject(MusicObjectCallBack* object)
{
	if (object == 0)
	{
		return;
	}
	const SlMutexLock lock(m_musicLock);
	if (m_musicObjects.GetSize() != 0 && m_musicObjects.m_ppItems == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_musicObjects.GetSize(); ++i)
	{
		if (m_musicObjects[i] == object)
		{
			m_musicObjects[i] = m_musicObjects[m_musicObjects.GetSize() - 1];
			m_musicObjects[m_musicObjects.GetSize() - 1] = 0;
			--m_musicObjects.m_count;
			return;
		}
	}
}

void SeAudio_WwiseManager::OnDeleteObjects()
{
	m_gameBankDefinition = 0;
	m_gameBanks.Destroy();
	m_pListenerDefinition = 0;
}

// each frame: the sound system flushed, then the bank loading advanced
void SeAudio_WwiseManager::OnUpdate()
{
	// Not in the original: the audio thread's update (Wwise's commands, then its frames) needs a slower tick (60 Hz),
	// as what it is sent comes at one; the banks' loading is checked at every tick
	if (SeTickRate::IsBaseTick())
	{
		SlAudio_Wwise::FlushSystem();
	}
	UpdateBankLoading();
}

void SeAudio_WwiseManager::LoadInitSoundBank()
{
	if (m_initState != kInit_None)
	{
		return;
	}
	m_gameBankDefinition = SeCreateNode<SeAudio_Wwise_SoundBank_DefinitionNode>();
	m_gameBankDefinition.Get()->SetUidName("SeAudio_Wwise_SoundBank_Definition_Node_GameManagedDef", 1);
	m_initState = kInit_Loading;
	SlAudio_Wwise::LoadBank("Init", m_initBankRequest, m_pCallbackObject);
}

// a playing sound's node, out of the graph (the wave audio's entries are dropped through this)
void SeAudio_WwiseManager::RemoveSoundNode(SePtr<SeGraphNode> node)
{
	if (node != 0)
	{
		node->RemoveFromGraph(1);
	}
}

// A bank the game asks for by name: the one it has, or a new instance named after the bank (node flags
// 0x30000) added to the game's banks, which grow by half.
SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::FindOrCreateBank(const SlStringT<char>& name)
{
	SeAudio_Wwise_SoundBank_InstanceNode* const found = FindGameBank(name);
	if (found != 0)
	{
		return found;
	}
	char nodeName[256];
	sprintf(nodeName, "%s%s", "SeAudio_SoundBank_InstanceNode_", name.AsChar());
	SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(m_gameBankDefinition.Get());
	const SePtr<SeAudio_Wwise_SoundBank_InstanceNode> bank = definition->Instance(nodeName, 0, 1);
	if (bank.Get() != 0)
	{
		bank->SetUidName(nodeName, 1);
		bank->m_bankName = name;
		bank->m_bankFlags &= ~SeAudio_Wwise_SoundBank_InstanceNode::kBankFlag_LoadOnStart;
		bank.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_DontShow | SeNodeBaseFlag_DontSave, 0);
		m_gameBanks.Add(bank.Get());
	}
	return bank.Get();
}

// a game bank found or made by name and loaded, once the manager has its bank definition
SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::LoadGameBank(const SlStringT<char>& name)
{
	if (m_gameBankDefinition.Get() == 0)
	{
		return 0;
	}
	SeAudio_Wwise_SoundBank_InstanceNode* const bank = FindOrCreateBank(name);
	if (bank != 0)
	{
		bank->Load();
	}
	return bank;
}

// LoadGameBank for a bank flagged as prepared (flag 8)
SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::PrepareGameBank(const SlStringT<char>& name)
{
	if (m_gameBankDefinition.Get() == 0)
	{
		return 0;
	}
	SeAudio_Wwise_SoundBank_InstanceNode* const bank = FindOrCreateBank(name);
	if (bank != 0)  // not in the original: the test
	{
		bank->m_bankFlags |= SeAudio_Wwise_SoundBank_InstanceNode::kBankFlag_Prepare;
		bank->Load();
	}
	return bank;
}

// the arrays cleared and given room for 128 entries (banks, game banks, environments, music
// objects), the event callback object made, the 2D parameter slots freed; priority 200, enabled
SeAudio_WwiseManager::SeAudio_WwiseManager()
	: m_pFrame(0), m_initState(kInit_None), m_initBankLoaded(kBanks_None), m_pLists(0)
{
	m_musicObjects.m_count = 0;
	m_banks.m_count = 0;
	m_gameBanks.Clear();
	m_environments.m_count = 0;
	m_musicObjects.Reserve(128);
	m_banks.Reserve(128);
	m_gameBanks.Reserve(128);
	m_environments.Reserve(128);
	SoundManagerCallBack* const callBack = new SoundManagerCallBack();
	m_pCallbackObject = callBack;
	callBack->m_pManager = this;
	for (unsigned int i = 0; i < kNum2DParameters; ++i)
	{
		m_2DInUse[i] = 0;
		m_2DObjects[i] = 0;
	}
	m_iPriority = 200;
	m_enabled = 1;
	m_allowRetrigger = 0;
}

SE_RTTI* SeAudio_WwiseManager::GetSE_RTTI() const  // 0x004F4FB0
{
	return &SeAudio_WwiseManager::m_SE_RTTI;
}

SE_RTTI* SeAudio_WwiseManager::GetSE_RTTIPtr() const
{
	return &SeAudio_WwiseManager::m_SE_RTTI;
}

SeManagerBase* SeAudio_WwiseManager::GetManager() const  // 0x004F4FC0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_WwiseManager::GetManagerListVisible()  // 0x004F4FE0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_WwiseManager::GetMetaFileSerialise() const  // 0x004F4FF0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_WwiseManager::SetMetaFileSerialise(unsigned int serialise)  // 0x004F5000
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The callback object deleted and the event lists destroyed; the member arrays and pointers go
// after (the owning arrays delete their elements).
SeAudio_WwiseManager::~SeAudio_WwiseManager()
{
	if (m_pCallbackObject != 0)
	{
		delete m_pCallbackObject;
		m_pCallbackObject = 0;
	}
	DestroyEventLists(this);
}

// The node becomes the last child of the scene's root.
void SeAudio_WwiseManager::AddToWorld(SePtr<SeGraphNode> node)
{
	SePtr<SeGraphNode> root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	root->AddChildTail(node);
}

// A message to the manager itself.
void SeAudio_WwiseManager::SendAudioEventMessage(int kind, int value)
{
	SeMessageBase message;
	message.m_pSender = this;
	message.m_pTarget = static_cast<SeNodeBase*>(0);
	message.m_value = value;
	message.m_kind = kind;
	OnMessage(&message);
}

// A listener is an instance of the one listener definition (made on the first call), named after its
// index and put into the world.
SePtr<SeAudio_Wwise_Listener_InstanceNode> SeAudio_WwiseManager::CreateListener(unsigned int index)
{
	if (m_pListenerDefinition.Get() == 0)
	{
		m_pListenerDefinition = SeCreateNode<SeAudio_Wwise_Listener_DefinitionNode>();
		SeDefinitionNode* const definition = m_pListenerDefinition.Get();
		definition->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
		if (m_pListenerDefinition.Get() == 0)
		{
			return SePtr<SeAudio_Wwise_Listener_InstanceNode>();
		}
	}
	SlStringT<char> name;
	name.Sprintf("Listener_%u", index);
	const SePtr<SeInstanceNode> instance = m_pListenerDefinition->Instance(name.AsChar(), 0, 1);
	SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(static_cast<SeAudio_Wwise_Listener_InstanceNode*>(instance.Get()));
	listener->SetListenerIndex(index);
	listener.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	AddToWorld(listener);
	return listener;
}

// The thirteen 2D objects, one for each set of output routes (all, each controller, the speaker with each), and the
// four listeners.
void SeAudio_WwiseManager::CreateAudioObjects()
{
	unsigned int masks[kNum2DChannels] = { 1, 0x3F, 0x3E, 2, 4, 8, 0x10, 0x20, 3, 5, 9, 0x11, 0x21 };
	for (int i = 0; i < 13; ++i)
	{
		SlStringT<char> name(GetName());
		SlStringT<char> route;
		route.Sprintf("_OutRoute%i", i);
		name += route;
		m_2DObjects[i] = name.GetHash();
		m_2DInUse[i] = static_cast<unsigned char>(SlAudio_Wwise::RegisterGameObj(m_2DObjects[i]));
		SlAudio_Wwise::SetGameObjControllerMask(m_2DObjects[i], masks[i]);
	}
	CreateListener(0);
	CreateListener(1);
	CreateListener(2);
	CreateListener(3);
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
}

// every event definition is triggered
void SeAudio_WwiseManager::OnTrigger()
{
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
	{
		static_cast<SeDefinitionNode*>(node->second)->OnTrigger();
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
}

void SeAudio_WwiseManager::OnMessage(SeMessageBase* message)
{
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
	{
		node->second->OnMessage(message);
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
}

// every instance of every event is reset (it stops), callbacks are cancelled, and with 0 the
// channels in use stop too
void SeAudio_WwiseManager::StopAllSounds(unsigned int keepChannels)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
	{
		SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node->second);
		if (definition == 0)
		{
			continue;
		}
		for (unsigned int i = 0; i < definition->GetInstances()->GetSize(); ++i)
		{
			const SePtr<SeInstanceNode> instance = definition->GetInstance(i);
			instance.Get()->OnReset();
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	--m_instanceWalks;
	m_instanceLock.Unlock();
	SlAudio_Wwise::CancelEventCallBack(m_pCallbackObject);
	if (keepChannels == 0)
	{
		for (unsigned int channel = 0; channel < kNum2DChannels; ++channel)
		{
			if (m_2DInUse[channel] != 0)
			{
				SlAudio_Wwise::StopAll(m_2DObjects[channel]);
			}
		}
	}
}

// The listeners that hear a sound, for every event, parameter control and volume event there is.
void SeAudio_WwiseManager::SetActiveListeners(unsigned int listeners)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator entry = m_pInstances->begin(); entry != m_pInstances->end(); ++entry)
	{
		SeNodeBase* const node = entry->second;
		if (node->GetSE_RTTIPtr()->IsA(SeAudio_Wwise_Event_InstanceNode::m_SE_RTTI))
		{
			static_cast<SeAudio_Wwise_Event_InstanceNode*>(node)->SetActiveListeners(listeners);
		}
		else if (node->GetSE_RTTIPtr()->IsA(SeAudio_Wwise_ParamControl_InstanceNode::m_SE_RTTI))
		{
			static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(node)->SetActiveListeners(listeners);
		}
		else if (node->GetSE_RTTIPtr()->IsA(SeAudio_Wwise_Event_Volume_InstanceNode::m_SE_RTTI))
		{
			static_cast<SeAudio_Wwise_Event_InstanceNode*>(node)->SetActiveListeners(listeners);
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

// the listener of that index among the listener definition's instances, made when
// there is none (eight at most)
SePtr<SeNodeBase> SeAudio_WwiseManager::GetListener(unsigned int index)
{
	if (index > 7)
	{
		return SePtr<SeNodeBase>();
	}
	if (m_pListenerDefinition.Get() != 0)
	{
		for (unsigned int i = 0; i < m_pListenerDefinition->GetInstances()->GetSize(); ++i)
		{
			const SePtr<SeNodeBase> listener(m_pListenerDefinition->GetInstance(i));
			if (listener.Get() != 0 && static_cast<const SeAudio_Wwise_Listener_InstanceNode*>(listener.Get())->GetListenerIndex() == index)
			{
				return listener;
			}
		}
	}
	return CreateListener(index);
}

// the first listener follows the main render node
void SeAudio_WwiseManager::OnPostManagersInitialised()
{
	const SePtr<SeNodeBase> listener(GetListener(0).Get());
	if (listener.Get() == 0)
	{
		return;
	}
	const SePtr<SeWindowNode> attached(SeWindowManager::GetDefaultWindow().Get());
	if (attached.Get() != 0)
	{
		static_cast<SeAudio_Wwise_Listener_InstanceNode*>(listener.Get())->SetAttachedNode(attached.Get());
	}
}

SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::UnLoadGameBank(const SlStringT<char>& name)
{
	if (m_gameBankDefinition.Get() == 0)
	{
		return 0;
	}
	SeAudio_Wwise_SoundBank_InstanceNode* const bank = FindGameBank(name);
	const SePtr<SeNodeBase> held(bank);
	if (bank != 0)
	{
		bank->UnLoad();
	}
	m_gameBanks.RemovePtr(SePtr<SeNodeBase>(bank), 0);
	return bank;
}

// a game bank unloaded and taken out of the game banks; the bank is returned (0 when the manager has none).
// A prepared game bank goes the same way.
SeAudio_Wwise_SoundBank_InstanceNode* SeAudio_WwiseManager::UnPrepareGameBank(const SlStringT<char>& name)
{
	return UnLoadGameBank(name);
}

// the SoundFrame connection and the manager's own lists
void SeAudio_WwiseManager::DestroyEventLists(SeAudio_WwiseManager* manager)
{
	if (manager->m_pFrame != 0)
	{
		delete manager->m_pFrame;
		manager->m_pFrame = 0;
	}
	if (manager->m_pLists != 0)
	{
		delete manager->m_pLists;
		manager->m_pLists = 0;
	}
}

// in the editor, every "Event_Picker" attribute of the definition gets the event names
void SeAudio_WwiseManager_UpdateEventPicker(SeAudio_WwiseManager* manager, SeDefinitionNode* definition)
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || definition == 0)
	{
		return;
	}
	const SeAttribute& attributes = definition->GetSE_RTTIPtr()->m_attributes;
	for (unsigned int i = 0; i < attributes.m_children.GetSize(); ++i)
	{
		SeAttribute* const attribute = attributes.m_children[i];
		if (!(attribute->m_name == SlStringT<char>("Event_Picker")))
		{
			continue;
		}
		if (manager->m_pFrame != 0)
		{
			manager->m_pFrame->UpdateEventList(SlAudio_WwiseSoundFrame::kType_Event, &attribute->m_enumNames, &attribute->m_enumValues);
		}
		else if (manager->m_pLists != 0)
		{
			manager->m_pLists->m_events.FillPicker(&attribute->m_enumNames, &attribute->m_enumValues);
		}
	}
}

void SoundManagerCallBack::OnCallBack(unsigned int request, int type, unsigned int*, float* values)
{
	SeAudio_WwiseManager* const manager = m_pManager;
	if (request == manager->m_initBankRequest)
	{
		switch (type)
		{
		case kCallBack_BankLoaded:
			manager->m_initState = SeAudio_WwiseManager::kInit_Loaded;
			m_pManager->m_initBankLoaded = SeAudio_WwiseManager::kBanks_LoadRequested;
			return;
		case kCallBack_BankFailed:
			manager->m_initState = SeAudio_WwiseManager::kInit_None;
			SlDebugPrintfNoLevel("\n SeAudio_WwiseManager Init.bnk failed to load subsequent banks may fail");
			return;
		}
	}
	if (!(type == 0x100 || type == 0x200 || type == 0x400 || type == 0x800 || type == 0x1000 || type == 0x2000 || type == 0x4000))
	{
		return;
	}
	const SlMutexLock lock(m_pManager->m_musicLock);
	for (unsigned int i = 0; i < m_pManager->m_musicObjects.GetSize(); ++i)
	{
		m_pManager->m_musicObjects[i]->OnNotification(type, values[0], values[1], values[2], values[3]);
	}
}

SeAudio_WwiseEventEntry::~SeAudio_WwiseEventEntry()
{
}

bool SeAudio_WwiseEventEntry::IsBefore(const SeAudio_WwiseEventEntry& other) const
{
	const SlStringT<char>& theirs = other.m_name.m_text;
	const char* const a = theirs.AsChar();
	const char* const b = m_name.m_text.AsChar();
	unsigned int i = 0;
	for (; i < theirs.m_uLength; ++i)
	{
		if (i < m_name.m_text.m_uLength&& a[i] != b[i])
		{
			return a[i] > b[i];
		}
	}
	return false;
}

void SeAudio_WwiseEventEntry::Set(const SlStringT<char>& name, int id)
{
	m_name.m_text = name;
	m_id = id;
}

SeAudio_WwiseEventEntry::SeAudio_WwiseEventEntry()
{
	m_name.m_text.Clear();
	m_id = -1;
}

void SeAudio_WwiseEventList::FillPicker(Se_TDataArray<SeAttributeEnumName>* names, Se_TDataArray<int>* ids) const
{
	names->DestroyAll();
	names->Add(SeAttributeEnumName("None"));
	int value = 1;
	for (unsigned int i = 0; i < m_entries.m_count; ++i)
	{
		const SeAudio_WwiseEventEntry& entry = (m_entries.m_flagsWord & kFlag_Sorted) != 0 ? m_entries[m_pIndex[i]] : m_entries[i];
		names->Add(entry.m_name);
		ids->Add(value++);
	}
}

SeAudio_WwiseEventLists::~SeAudio_WwiseEventLists()
{
}

// a type marked stale is read again from SoundFrame (its objects' names, id 0), indexed and sorted
// by name; then the picker is filled from it
void SeAudio_WwiseSoundFrame::UpdateEventList(unsigned int type, Se_TDataArray<SeAttributeEnumName>* names, Se_TDataArray<int>* ids)
{
	if (m_stale[type] != 0)
	{
		ResetList(type);
		SlAudio_WwiseSoundFrameItem item;
		item.m_pName = 0;
		item.m_id = 0;
		while (NextItem(type, &item))
		{
			SlStringT<char> name;
			SlString16toSlString(item.m_pName, name);
			SeAudio_WwiseEventEntry entry;
			entry.Set(name, 0);
			m_lists[type].m_entries.Add(entry);
		}
		SeAudio_WwiseEventList& list = m_lists[type];
		if (list.m_entries.m_count != 0)
		{
			if (list.m_indexCapacity < list.m_entries.m_capacity)
			{
				delete[] list.m_pIndex;
				list.m_indexCapacity = list.m_entries.m_capacity;
				list.m_pIndex = new unsigned int[list.m_entries.m_capacity];
			}
			for (unsigned int i = 0; i < list.m_entries.m_count; ++i)
			{
				list.m_pIndex[i] = i;
			}
			unsigned int remaining = list.m_entries.m_count;
			if (remaining != 0)
			{
				do
				{
					bool swapped = false;
					for (unsigned int i = 1; i < remaining; ++i)
					{
						if (!list.m_entries[list.m_pIndex[i - 1]].IsBefore(list.m_entries[list.m_pIndex[i]]))
						{
							const unsigned int held = list.m_pIndex[i - 1];
							list.m_pIndex[i - 1] = list.m_pIndex[i];
							list.m_pIndex[i] = held;
							swapped = true;
						}
					}
					if (!swapped)
					{
						break;
					}
				} while (--remaining != 0);
			}
			list.m_entries.m_flagsWord |= SeAudio_WwiseEventList::kFlag_Sorted;
		}
		m_stale[type] = 0;
	}
	m_lists[type].FillPicker(names, ids);
}

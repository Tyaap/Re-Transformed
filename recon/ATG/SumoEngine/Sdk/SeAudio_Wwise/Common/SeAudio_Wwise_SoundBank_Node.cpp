#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/SeAudio_Wwise_SoundBank_Node.h"
#include "SeAudio_WwiseManager.h"

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"  // AK_Success, AK_BankAlreadyLoaded

#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <string.h>
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

class SeMenu;

// A sound bank instance: its file (m_bankName) and the bank name Wwise knows (m_strippedName:
// the file name without its folders and extension), its state (m_state: 0 idle, 3 unloading,
// 4 loading, 5 done, 6 failed), the bank id, its flags (1 loaded, 4 loaded at start, 8 prepared
// rather than loaded) and the callback object Wwise reports to (pointing back at the bank). The
// manager keeps every bank (m_banks). A bank is ready when nothing is pending: idle, done or
// failed.

namespace
{
	enum
	{
		kState_Idle = 0,
		kState_Unloading = 3,
		kState_Loading = 4,
		kState_Done = 5,
		kState_Failed = 6
	};

	enum
	{
		kBankFlag_Loaded = 1,
		kBankFlag_Prepare = 8
	};
}

// a bank taken out of the manager's banks (the last one moves into its place)
void SeAudio_WwiseManager::RemoveBank(SeAudio_Wwise_SoundBank_InstanceNode* bank)
{
	const unsigned int count = m_banks.GetSize();
	if (count != 0 && m_banks.m_ppItems == 0)
	{
		return;
	}
	unsigned int index = 0;
	if (count == 0)
	{
		return;
	}
	SeAudio_Wwise_SoundBank_InstanceNode** const banks = m_banks.m_ppItems;
	for (SeAudio_Wwise_SoundBank_InstanceNode** at = banks; *at != bank; ++at)
	{
		if (++index >= count)
		{
			return;
		}
	}
	if (count == 0 || banks != 0)
	{
		banks[index] = banks[count - 1];
		m_banks[m_banks.GetSize() - 1] = 0;
		--m_banks.m_count;
	}
}

void SeAudio_Wwise_SoundBank_DefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Audio";
}

// a bank no longer loaded: back to done and out of its manager
void SeAudio_Wwise_SoundBank_InstanceNode::OnUnloaded()
{
	m_bankFlags &= ~kBankFlag_Loaded;
	m_state = kState_Done;
	SeAudio_WwiseManager* const manager = static_cast<SeAudio_WwiseManager*>(GetManager());
	if (manager != 0)
	{
		manager->RemoveBank(this);
	}
}

int SeAudio_Wwise_SoundBank_InstanceNode::IsReady()
{
	const int state = m_state;
	return (state == kState_Idle || state == kState_Done || state == kState_Failed) ? 1 : 0;
}

// Wwise's report on the bank: AK_Success finishes a load (or an unload waiting on it), AK_BankAlreadyLoaded means
// it was in memory already, anything else fails it (the last two arguments, Wwise's memory pool
// and cookie, are unused)
void SoundBankCallback::OnCallBack(unsigned int bankId, int result, unsigned int*, float*)
{
	SeAudio_Wwise_SoundBank_InstanceNode* const bank = m_pBank;
	if (bankId != bank->m_bankId)
	{
		return;
	}
	switch (result)
	{
	case AK_Success:
		if (bank->m_state == kState_Loading)
		{
			bank->m_bankFlags |= kBankFlag_Loaded;
			bank->m_state = kState_Done;
		}
		if (m_pBank->m_state == kState_Unloading)
		{
			m_pBank->OnUnloaded();
		}
		break;
	case AK_BankAlreadyLoaded:
		SlDebugPrintfNoLevel("\n SeAudio_Wwise_SoundBank_InstanceNode: Bank Already in memory");
		m_pBank->m_bankFlags |= kBankFlag_Loaded;
		m_pBank->m_state = kState_Done;
		break;
	default:
		bank->m_state = kState_Failed;
		break;
	}
}

SeManagerBase* SeAudio_Wwise_SoundBank_InstanceNode::GetManager() const
{
	if (m_SE_RTTI.m_ppManager != 0 && *m_SE_RTTI.m_ppManager != 0)
	{
		return *m_SE_RTTI.m_ppManager;
	}
	return 0;
}

// room for 512 instances from the start
SeAudio_Wwise_SoundBank_DefinitionNode::SeAudio_Wwise_SoundBank_DefinitionNode()
{
	const_cast<Se_TPointerArray<SeInstanceNode>*>(GetInstances())->Reserve(0x200);
}

SE_RTTI* SeAudio_Wwise_SoundBank_DefinitionNode::GetSE_RTTI() const  // 0x004F8540
{
	return &SeAudio_Wwise_SoundBank_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_SoundBank_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_SoundBank_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_SoundBank_DefinitionNode::GetManager() const  // 0x004F8550
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_SoundBank_DefinitionNode::GetManagerListVisible()  // 0x004F8570
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_SoundBank_DefinitionNode::GetMetaFileSerialise() const  // 0x004F8580
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_SoundBank_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F8590
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the bank name: the file's name without folders, cut at its extension
void SeAudio_Wwise_SoundBank_InstanceNode::StripBankName()
{
	const char* const filename = m_bankName.GetFilename();
	SlStringT<char>::IntAssign(m_strippedName, filename, SlStringT<char>::IntGetLength(filename));
	const char* const text = m_strippedName.AsChar();
	for (unsigned int i = 0; i < m_strippedName.m_uLength; ++i)
	{
		if (text[i] == '.')
		{
			m_strippedName.SetChopExtension();
			return;
		}
	}
}

SeAudio_Wwise_SoundBank_InstanceNode::SeAudio_Wwise_SoundBank_InstanceNode()
	: m_state(0), m_bankId(0)
{
	m_bankFlags = 0;
	if (SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI.m_ppManager != 0 && *SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI.m_ppManager != 0)
	{
		static_cast<SeAudio_WwiseManager*>(*SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI.m_ppManager)->AddBank(this);
	}
	SoundBankCallback* const callback = new SoundBankCallback();
	m_pCallback = callback;
	m_pCallback->m_pBank = this;
	m_bankName.Clear();
	m_strippedName.Clear();
	m_unknown1B4 = 0;
	m_unknown1B8 = 0;
	m_unknown1BC = 0;
}

// out of the manager, the callback dropped (no PC copy, in line at each call)
void SeAudio_Wwise_SoundBank_InstanceNode::CleanUp()
{
	SeAudio_WwiseManager* const manager = static_cast<SeAudio_WwiseManager*>(GetManager());
	if (manager != 0)
	{
		manager->RemoveBank(this);
	}
	if (m_pCallback != 0)
	{
		SlAudio_Wwise::CancelBankCallBack(m_pCallback);
		delete m_pCallback;
		m_pCallback = 0;
	}
}

SE_RTTI* SeAudio_Wwise_SoundBank_InstanceNode::GetSE_RTTI() const  // 0x004F8730
{
	return &SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_SoundBank_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_SoundBank_InstanceNode::m_SE_RTTI;
}

int SeAudio_Wwise_SoundBank_InstanceNode::GetManagerListVisible()  // 0x004F8740
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_SoundBank_InstanceNode::GetMetaFileSerialise() const  // 0x004F8750
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_SoundBank_InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F8760
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// cleaned up (the two strings go with the members)
SeAudio_Wwise_SoundBank_InstanceNode::~SeAudio_Wwise_SoundBank_InstanceNode()
{
	CleanUp();
}

void SeAudio_Wwise_SoundBank_InstanceNode::OnDelete()
{
	CleanUp();
	SeInstanceNode::OnDelete();
}

int SeAudio_Wwise_SoundBank_InstanceNode::OnScheduledForDeletion()
{
	CleanUp();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// a bank not loaded yet (idle or done) starts loading (or preparing, flag 8); failing to start
// fails it
void SeAudio_Wwise_SoundBank_InstanceNode::Load()
{
	if ((m_bankFlags & kBankFlag_Loaded) != 0 || (m_state != kState_Done && m_state != kState_Idle))
	{
		return;
	}
	StripBankName();
	m_state = kState_Loading;
	bool started;
	if ((m_bankFlags & kBankFlag_Prepare) == 0)
	{
		started = SlAudio_Wwise::LoadBank(m_strippedName.AsChar(), m_bankId, m_pCallback);
	}
	else
	{
		started = SlAudio_Wwise::PrepareBank(m_strippedName.AsChar(), m_bankId, m_pCallback);
	}
	if (!started)
	{
		m_state = kState_Failed;
	}
}

// a loaded bank (done) starts unloading
void SeAudio_Wwise_SoundBank_InstanceNode::UnLoad()
{
	if ((m_bankFlags & kBankFlag_Loaded) == 0 || m_state != kState_Done)
	{
		return;
	}
	StripBankName();
	bool started;
	if ((m_bankFlags & kBankFlag_Prepare) == 0)
	{
		started = SlAudio_Wwise::UnLoadBank(m_strippedName.AsChar(), m_pCallback);
	}
	else
	{
		started = SlAudio_Wwise::UnPrepareBank(m_strippedName.AsChar(), m_bankId, m_pCallback);
	}
	if (started)
	{
		m_state = kState_Unloading;
	}
}

SePtr<SeInstanceNode> SeAudio_Wwise_SoundBank_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_SoundBank_InstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeAudio_Wwise_SoundBank_InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_SoundBank_InstanceNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SoftResetManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <map>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SoftResetState.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/RaceAppFrontEnd.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SeCore/Common/SeApp.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at (when set), GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.
// The state block itself (0x28 bytes from the global allocator): the words above, then the
// listeners (a std::map from listener to an unused word; its head node is made with the block).
// A reset's two stages: while polling, each listener is asked and leaves once it says it is done;
// with none left the reset runs (through the callback when one is set, otherwise by triggering the
// front end) and the system switches itself off.

class SeMenu;

namespace
{
	// SoftResetState::m_stage. Guessed: the names.
	enum
	{
		kStage_None = 0,
		kStage_TellListeners = 1,
		kStage_Finish = 2
	};
}

SoftResetManager* SoftResetManager::ms_pSE_RTTI_SINGLETON;        // 0x00E9A3F0

void SoftResetManager::EnableSystem()
{
	m_pState->m_enabled = 1;
}

void SoftResetManager::DisableSystem()
{
	m_pState->m_enabled = 0;
}

void SoftResetManager::EnablePolling()
{
	++m_pState->m_polling;
}

void SoftResetManager::DisablePolling()
{
	if (m_pState->m_polling > 0)
	{
		--m_pState->m_polling;
	}
}

// starts a reset of the type when the system is enabled and none is in progress
int SoftResetManager::Reset(SoftResetType type)
{
	SoftResetState* const state = m_pState;
	if (state->m_enabled == 0 || state->m_inProgress != 0)
	{
		return 0;
	}
	state->m_type = type;
	m_pState->m_stage = kStage_TellListeners;
	m_pState->m_inProgress = 1;
	return 1;
}

int SoftResetManager::IsResetInProgress() const
{
	return m_pState->m_inProgress;
}

void SoftResetManager::SetSoftResetCallbackFunc(void (*callback)(SoftResetType))
{
	m_pState->m_pCallback = callback;
}

void SoftResetManager::ClearSoftResetCallbackFunc()
{
	m_pState->m_pCallback = 0;
}

int SoftResetManager::OnCreate()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
	return 1;
}

void SoftResetManager::OnTrigger()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
}

void SoftResetManager::OnStopTrigger()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
}

void SoftResetManager::OnUpdate()
{
	GameManager::DLCUpdate();
	SoftResetState* const state = m_pState;
	switch (state->m_stage)
	{
	case kStage_TellListeners:
		if (state->m_polling > 0)
		{
			::std::map<SoftResetInterface*, int>::iterator it = state->m_listeners.begin();
			while (it != m_pState->m_listeners.end())
			{
				if (it->first->SoftReset() != 0)
				{
					m_pState->m_listeners.erase(it++);
				}
				else
				{
					++it;
				}
			}
			if (m_pState->m_listeners.empty())
			{
				m_pState->m_stage = kStage_Finish;
			}
		}
		break;
	case kStage_Finish:
		if (state->m_pCallback != 0)
		{
			state->m_pCallback(state->m_type);
			m_pState->m_pCallback = 0;
		}
		else
		{
			RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
		}
		m_pState->m_stage = kStage_None;
		m_pState->m_inProgress = 0;
		SumoPlatform::GetInstance();
		SlInput::SetFocusChannel(1);
		m_pState->m_enabled = 0;
		break;
	}
}

void SoftResetManager::OnClose()
{
}

void SoftResetManager::OnDeleteObjects()
{
}

void SoftResetManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void SoftResetManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x005768C0 folded on PC with RaceApp_FrontEndManager::OnOpen
int SoftResetManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}

// the listeners do not change during a reset; 1 when the listener was removed
int SoftResetManager::RemoveListener(SoftResetInterface* listener)
{
	SoftResetState* const state = m_pState;
	if (state->m_inProgress == 0)
	{
		const std::map<SoftResetInterface*, int>::iterator found = state->m_listeners.find(listener);
		if (found != state->m_listeners.end())
		{
			state->m_listeners.erase(found);
			return 1;
		}
	}
	return 0;
}

// 1 when the listener was added: not during a reset, and only once
int SoftResetManager::AddListener(SoftResetInterface* listener)
{
	SoftResetState* const state = m_pState;
	if (state->m_inProgress == 0)
	{
		if (state->m_listeners.find(listener) == state->m_listeners.end())
		{
			state->m_listeners.insert(std::pair<SoftResetInterface* const, int>(listener, 0));
			return 1;
		}
	}
	return 0;
}

SoftResetState::SoftResetState()
	: m_enabled(0), m_polling(0), m_inProgress(0), m_stage(kStage_None), m_type(SoftResetType_None), m_pCallback(0)
{
}

SoftResetManager::SoftResetManager()
{
	m_pState = new SoftResetState();
	m_iPriority = 0xFFFFFF;
}

SE_RTTI* SoftResetManager::GetSE_RTTI() const
{
	return &SoftResetManager::m_SE_RTTI;
}

SE_RTTI* SoftResetManager::GetSE_RTTIPtr() const
{
	return &SoftResetManager::m_SE_RTTI;
}

int SoftResetManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SoftResetManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SoftResetManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SoftResetManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// the state block goes with the manager (its listener map torn down), then the manager base
SoftResetManager::~SoftResetManager()
{
	delete m_pState;
}

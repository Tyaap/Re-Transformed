#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeManagerBase.h"
#include "TriggerPhantomManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeParticle/Common/SeParticleCloner.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

// the debug toggle RaceHandler exposes (the original's g_bShowTriggerPhantoms); nothing reads it on PC
int g_bShowTriggerPhantoms;                                                 // 0x00E9A918

void TriggerPhantomManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

unsigned int TriggerPhantomManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

int TriggerPhantomManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

SeManagerBase* TriggerPhantomManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void TriggerPhantomManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/phantom.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/phantom.bmp";
	m_SE_RTTI.m_pszCategory = "TriggerPhantom";
}

int TriggerPhantomManager::OnReset()
{
	m_forcedLap = -1;
	m_requested = -1;
	return SeManagerBase::OnReset();
}

// drops every particle system the manager's cloner made (the world's destructor calls this)
void TriggerPhantomManager::ClearParticleClones()
{
	if (m_pParticleCloner != 0)
	{
		m_pParticleCloner->Clear();
	}
}

void TriggerPhantomManager::OnPostIntegrate(float)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		TriggerPhantomInstanceNode* const phantom = static_cast<TriggerPhantomInstanceNode*>(node->second);
		if (phantom->GetSE_RTTIPtr()->IsA(TriggerPhantomInstanceNode::m_SE_RTTI) && (phantom->m_nodeFlags & SeNodeBaseFlag_UpdateActive) != 0 &&
			phantom->m_numActivations >= 0 && RaceHandler::m_eRaceSituation != ::eRaceSituation_None)
		{
			phantom->m_flags |= TriggerPhantomInstanceNode::kFlag_CheckingPairs;
			phantom->m_previousRacerHitMask = phantom->m_racerHitMask;
			phantom->m_racerHitMask = 0;
			if (phantom->m_pPhantom != 0)
			{
				phantom->m_pPhantom->InternalCheckPairs(0);
			}
			phantom->m_flags &= ~TriggerPhantomInstanceNode::kFlag_CheckingPairs;
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

namespace
{
	const int kActivations_LastOne = 1;
}

// Skipping to a lap: for each lap before it, the first car's lap is set and the track is swept in
// 200 steps; at each step every lap trigger phantom (an active one, not disabled, enabled for that
// lap, the start trigger or flagged 0x200, not flagged 0x20, with a tracker) whose tracker lies
// before the step fires. The starting grid then moves to the lap.
void TriggerPhantomManager::TriggerToLap(int lap)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const float step = trackLength / 200.0f;
	Racer* const car = RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 ? RaceHandler::m_ppCar[0] : 0;
	for (int i = 0; i < lap; ++i)
	{
		car->m_pRacerStats->SetCurrentLap(i, 1);
		for (float along = 0.0f; along < trackLength; along += step)
		{
			const SeManagedNodeMap::const_iterator end = m_pInstances->end();
			for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != end; ++node)
			{
				TriggerPhantomInstanceNode* const trigger = static_cast<TriggerPhantomInstanceNode*>(node->second);
				if (trigger->IsA(TriggerPhantomInstanceNode::m_SE_RTTI) && (trigger->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) &&
					(~trigger->m_nodeFlags & SeNodeBaseFlag_DisableThisUpdate) != 0 && trigger->m_lapEnabled[i] != 0 &&
					(trigger->m_numActivations == kActivations_LastOne || (trigger->m_flags & TriggerPhantomInstanceNode::kFlag_OncePerRacer) != 0) &&
					(trigger->m_flags & TriggerPhantomInstanceNode::kFlag_OnLoad) == 0 && trigger->m_pTracker != 0)
				{
					const float distance = trigger->m_pTracker->GetTrackDist();
					if (distance < along)
					{
						::MessageManager::Update();
						trigger->ForceActivation(1);
					}
				}
			}
		}
	}
	RaceHandler::InitStartingGrid(lap + 1);
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

TriggerPhantomManager::TriggerPhantomManager()
{
	m_enabled = 0;
	m_forcedLap = -1;
	m_requested = -1;
	SetUidName("TriggerPhantomManager", 1);
	m_pParticleCloner = new SeParticleCloner;
}

TriggerPhantomManager::~TriggerPhantomManager()
{
	delete m_pParticleCloner;
}

TriggerPhantomManager* TriggerPhantomManager::ms_pSE_RTTI_SINGLETON;                        // 0x00E9A3D8  (TriggerPhantomManager *)

// On load, every trigger phantom instance flagged to fire on load (0x20) fires: first those of the
// trigger phantom definitions not tagged "GameMode", then the tagged ones (both locks held).
void TriggerPhantomManager::TriggerOnLoads()
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	m_definitionLock.Lock();
	++m_definitionWalks;
	Se_TPointerArray<SeManagedNode > tagged;
	FindInstancesByTag("GameMode", tagged);
	for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
	{
		SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node->second);
		if (definition == 0)
		{
			continue;
		}
		for (unsigned int i = 0; i < definition->GetInstances()->GetSize(); ++i)
		{
			if (definition->DerivesFrom(TriggerPhantomDefinitionNode::m_SE_RTTI) == 0)
			{
				continue;
			}
			const SePtr<TriggerPhantomInstanceNode > trigger(static_cast<TriggerPhantomInstanceNode*>(definition->GetInstance(i).Get()));
			const int index = tagged.IndexOf(trigger.Get());
			if ((index == -1 || tagged[index] == 0) && trigger.Get() != 0 && (trigger->m_flags & TriggerPhantomInstanceNode::kFlag_OnLoad) != 0)
			{
				trigger->ForceActivation(1);
			}
		}
	}
	for (unsigned int i = 0; i < tagged.GetSize(); ++i)
	{
		const SePtr<TriggerPhantomInstanceNode > trigger(static_cast<TriggerPhantomInstanceNode*>(tagged[i]));
		if (trigger.Get() != 0 && (trigger->m_flags & TriggerPhantomInstanceNode::kFlag_OnLoad) != 0)
		{
			trigger->ForceActivation(1);
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

// a lap trigger requested (-1 for none) is carried out once and remembered
void TriggerPhantomManager::OnUpdate()
{
	if (m_requested != -1)
	{
		TriggerToLap(m_requested);
		m_forcedLap = m_requested;
		m_requested = -1;
	}
}

SE_RTTI* TriggerPhantomManager::GetSE_RTTI() const
{
	return &TriggerPhantomManager::m_SE_RTTI;
}

SE_RTTI* TriggerPhantomManager::GetSE_RTTIPtr() const
{
	return &TriggerPhantomManager::m_SE_RTTI;
}

void TriggerPhantomManager::Close()
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void TriggerPhantomManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x005768C0 folded on PC with RaceApp_FrontEndManager::OnOpen
int TriggerPhantomManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}

// 0x0066F550 folded on PC with CameoObjectManager::OnDump
int TriggerPhantomManager::OnDump()
{
	return this->::SeManagerBase::OnDump();
}

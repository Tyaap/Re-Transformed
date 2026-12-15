#include "Racer.h"
#include "RacerAudio.h"
#include "GameManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "VehicleAudio.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/RacingGame/VehicleAudioBoat.h"
#include "Libraries/Race/Source/RacingGame/VehicleAudioCar.h"
#include "Libraries/Race/Source/RacingGame/VehicleAudioPlane.h"
#include "SeCore/Common/SePtr.h"
#include "VehicleAudioInstanceMap.h"
#include "GameDatabase.h"
#include "GameConfig.h"
#include "VehicleAudioInfo.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "SeCore/Common/SeTickRate.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const int kNumVehicles = 4;

	const int kVehicles = 3;
	const int kParams = 14;
	const int kEngineEvents = 15;
	const int kFirstSurfaceEvent = 16;
	const int kEndSurfaceEvent = 26;
}

void RacerAudio::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void RacerAudio::KillSwitch(unsigned int killed)
{
	m_muted = killed;
	VehicleAudioBase** const vehicles = m_pVehicles;
	for (int i = 0; i < kNumVehicles; ++i)
	{
		if (vehicles[i] != 0)
		{
			vehicles[i]->Reset();
		}
	}
	m_state = eDriveMode_Any;
	m_podiumMode = 0;
	for (int i = 0; i < kNumVehicles; ++i)
	{
		if (vehicles[i] != 0)
		{
			vehicles[i]->KillSwitch(killed);
		}
	}
}

void RacerAudio::SetVolume(float volume)
{
	VehicleAudioBase** const vehicles = m_pVehicles;
	for (int i = 0; i < kNumVehicles; ++i)
	{
		if (vehicles[i] != 0)
		{
			vehicles[i]->SetVolume(volume);
		}
	}
}

void RacerAudio::DoRespot()
{
	if (m_muted != 0)
	{
		return;
	}
	VehicleAudioBase** const vehicles = m_pVehicles;
	for (int i = 0; i < kNumVehicles; ++i)
	{
		if (vehicles[i] != 0)
		{
			vehicles[i]->Reset();
		}
	}
	m_podiumMode = 0;
	m_state = eDriveMode_Any;
	VehicleAudioBase* const& current = vehicles[m_pRacer->m_driveMode];
	if (current != 0)
	{
		current->Enable();
	}
}

// The driver mode goes back to eDriveMode_Any.
void RacerAudio::ResetDriverMode()
{
	m_state = eDriveMode_Any;
}

void RacerAudio::PlayAudioOnRacerEngine(const char* event)
{
	VehicleAudioBase* const current = m_pVehicles[m_pRacer->m_driveMode];
	if (current == 0 || current->GetNumInstances(VehicleAudioDefNodes_Engine) == 0)
	{
		return;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const instance = m_pVehicles[m_pRacer->m_driveMode]->GetInstance(VehicleAudioDefNodes_Engine, 0);
	SlAudio_Wwise::PostEvent(event, instance->m_gameObject, 0, 0);
}

// one of the racer's sound node groups is heard by the given listeners on each
// of its four vehicle sound objects.
void RacerAudio::SetListenersMask(VehicleAudioDefNodes nodes, unsigned int mask)
{
	for (int i = 0; i < kNumVehicles; ++i)
	{
		if (m_pVehicles[i] != 0)
		{
			m_pVehicles[i]->SetActiveListeners(nodes, mask);
		}
	}
}

RacerAudio::RacerAudio()
{
	m_state = eDriveMode_Any;
	m_disabled = 0;
	m_created = 0;
	m_muted = 0;
	m_noNameHash = Hash("(unknown)");
	m_pVehicles[0] = 0;
	m_pVehicles[1] = 0;
	m_pVehicles[2] = 0;
	m_pVehicles[3] = 0;
}

// RacerAudio's destructor: its four vehicle sounds are deleted.
RacerAudio::~RacerAudio()
{
	VehicleAudioBase** vehicle = m_pVehicles;
	int count = kNumVehicles;
	do
	{
		if (*vehicle != 0)
		{
			delete *vehicle;
			*vehicle = 0;
		}
		++vehicle;
	} while (--count != 0);
}

// One vehicle audio per drive mode, each with instances of its first two definitions on the mode's
// entity. A change of drive mode (eDriveMode_Any = none) silences the old vehicle, starts the new one and, for
// a human, plays the transform; the current vehicle then updates.
void RacerAudio::UpdateAudio(float dt)
{
	if (m_disabled != 0)
	{
		return;
	}
	const int mode = m_pRacer->m_driveMode;
	if (m_state != mode && mode != eDriveMode_Any)
	{
		if (m_pVehicles[m_state] != 0)
		{
			m_pVehicles[m_state]->Disable();
			m_pVehicles[m_state]->Reset();
		}
		if (m_pVehicles[m_pRacer->m_driveMode] != 0)
		{
			m_pVehicles[m_pRacer->m_driveMode]->Enable();
			Racer* const racer = m_pRacer;
			if (racer->IsHumanControlled())
			{
				m_pVehicles[racer->m_driveMode]->Transform(m_state, racer->m_driveMode);
			}
		}
	}
	if (m_pVehicles[m_pRacer->m_driveMode] != 0)
	{
		m_pVehicles[m_pRacer->m_driveMode]->Update(dt);
	}
	m_state = m_pRacer->m_driveMode;
}

void RacerCollisionListener_ShowHeldHits(RacerCollisionListener* listener);  // RacerCollisionListener.cpp
void RacerCollisionListener_HideHeldHits(RacerCollisionListener* listener);

void RacerAudio::UpdateService(float)
{
	// not in the original: needs a slower tick (60 Hz): the vehicles' sounds go to Wwise in its frames (1024 samples, about
	// 21 ms) and the engines' simulation steps in whole milliseconds (RacerAudio.h)
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs == 0)
	{
		return;
	}
	if ((GameManager::ms_pSE_RTTI_SINGLETON->m_online == 0 || !m_pRacer->IsUnderAiControl()) && m_muted == 0)
	{
		// not in the original: the vehicles' collision sounds see the strongest hit since the last update (above 60 Hz
		// the steps between clear it; RacerCollisionListener.cpp)
		for (unsigned int i = 0; i < kVehicles; ++i)
		{
			RacerCollisionListener_ShowHeldHits(m_pRacer->m_models[i].m_pListener);
		}
		UpdateAudio(held.m_dt);
		for (unsigned int i = 0; i < kVehicles; ++i)
		{
			RacerCollisionListener_HideHeldHits(m_pRacer->m_models[i].m_pListener);
		}
	}
}

// One of the vehicle's definitions (engine, surface contact, ...), held while the caller uses it.
SePtr<SeDefinitionNode> VehicleAudioBase::GetDefinition(VehicleAudioDefNodes node)
{
	return m_definitions[node];
}

// the entity added to the map's parents when there is one
void RacerAudio::AddEntityIfValid(VehicleAudio_InstanceMap* map, SePtr<SeInstanceTransformNode> entity)
{
	if (entity.Get() != 0 && map != 0)
	{
		map->m_parents.Add(entity.Get());
	}
}

void RacerAudio::CreateAudioNodes()
{
	m_pVehicles[0] = new VehicleAudioCar(m_pRacer, eVehicleType_Car);
	m_pVehicles[1] = new VehicleAudioPlane(m_pRacer, eVehicleType_Plane);
	m_pVehicles[2] = new VehicleAudioBoat(m_pRacer, eVehicleType_Boat);
	SeInstanceTransformNode* const entities[kVehicles] =
		{ m_pRacer->m_models[eVehicleType_Car].m_pEntity.Get(), m_pRacer->m_models[eVehicleType_Plane].m_pEntity.Get(),
		m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get() };
	for (int mode = 0; mode < kVehicles; ++mode)
	{
		for (int definition = 0; definition < 2; ++definition)
		{
			VehicleAudio_InstanceMap map(definition, mode);
			AddEntityIfValid(&map, entities[mode]);
			m_pVehicles[mode]->CreateInstanceNodes(&map);
		}
	}
}

void RacerAudio::PopulateAudioNodes()
{
	if (m_pRacer == 0)
	{
		return;
	}
	const VehicleAudioInfo* const info = GameDatabase::GetVehicleAudio(m_pRacer->m_pRacerInfo->m_hash);
	if (info == 0)
	{
		return;
	}
	const SlStringT<char> unknown("(unknown)");
	for (int mode = 0; mode < kVehicles; ++mode)
	{
		for (int i = 0; i < kParams; ++i)
		{
			if (info->m_pRtpcNames[i * kVehicles + mode] != 0 && Hash(info->m_pRtpcNames[i * kVehicles + mode]) != m_noNameHash)
			{
				m_pVehicles[mode]->AddParamMap(static_cast<VehicleAudioParams>(i), info->m_pRtpcNames[i * kVehicles + mode]);
			}
		}
		for (int i = 0; i < kEngineEvents; ++i)
		{
			const char* const name = info->m_pEventNames[i * kVehicles + mode];
			if (name != 0 && Hash(name) != m_noNameHash)
			{
				const SePtr< SeAudio_Wwise_ParamControl_DefinitionNode> node(
					static_cast<SeAudio_Wwise_ParamControl_DefinitionNode*>(m_pVehicles[mode]->GetDefinition(VehicleAudioDefNodes_Engine).Get()));
				if (node.Get() != 0)
				{
					node.Get()->AddEvent(SlStringT<char>(name), i);
				}
			}
		}
		const int control = m_pRacer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			SlDebugPrintfNoLevel("Don't add surface contact events for %s's car\n", m_pRacer->m_pRacerInfo->m_pDisplayName);
			continue;
		}
		for (int i = kFirstSurfaceEvent; i < kEndSurfaceEvent; ++i)
		{
			const char* const name = info->m_pEventNames[i * kVehicles + mode];
			if (name != 0 && Hash(name) != m_noNameHash)
			{
				const SePtr< SeAudio_Wwise_ParamControl_DefinitionNode> node(
					static_cast<SeAudio_Wwise_ParamControl_DefinitionNode*>(m_pVehicles[mode]->GetDefinition(VehicleAudioDefNodes_SurfaceContact).Get()));
				if (node.Get() != 0)
				{
					node.Get()->AddEvent(SlStringT<char>(name), i);
				}
			}
		}
	}
}

void RacerAudio::InitialiseService()
{
	if (m_pRacer == 0 || !(GameManager::ms_pSE_RTTI_SINGLETON->m_online == 0 || !m_pRacer->IsUnderAiControl()))
	{
		return;
	}
	if (m_created == 0)
	{
		CreateAudioNodes();
		PopulateAudioNodes();
		VehicleAudioBase** const vehicles = m_pVehicles;
		for (int i = 0; i < kNumVehicles; ++i)
		{
			if (vehicles[i] != 0)
			{
				vehicles[i]->Disable();
			}
		}
	}
	m_created = 1;
	m_podiumMode = 0;
}

#include "AudioGameSyncs.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/VehicleAudio.h"
#include "World.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "VehicleAudioInstanceMap.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeNodeBase.h"
#include <stdio.h>
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/GameManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/RacingGame/SurfaceType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

extern const char* g_VehicleAudio_DefinitionKinds[3] = { "_Engine", "_SurfaceContact", "_Driver" };                    // 0x00B64FA8 (by definition)
extern const char* g_VehicleAudio_InstanceSuffixes[4] = { "_Car", "_Plane", "_Boat", "_Transformer" };    // 0x00B64FB4 (by vehicle kind)
float g_VehicleAudio_CollisionRetrigger = 0.5f;                             // 0x00B64FE0
float g_VehicleAudio_ContactTimeLimit = 0.5f;                               // 0x00B64FE8

unsigned char g_VehicleAudio_UpdateSurfaceContact = 1;                      // 0x00B64E7C
unsigned char g_VehicleAudio_UpdateEngine = 1;                              // 0x00B64E7D
unsigned char g_VehicleAudio_UpdateCollisions = 1;                          // 0x00B64E7E

SlStringT<char> g_VehicleAudio_UnusedName;                                    // 0x00BC7924 (nothing reads it)
SlStringT<char> g_AirTimeName("AirTime");                                     // 0x00BC7944

namespace
{
	const double kFirstStep = 0.02f;
	const double kSecondStep = 0.2f;
	const double kThirdStep = 10.0;
}

// VehicleAudioGeneral_Tweaks: the general tuning defaults (the object is set up statically; nothing calls the constructor).

VehicleAudioGeneral_Tweaks::VehicleAudioGeneral_Tweaks()
{
	m_unknown0 = 0.5f;
	m_unknown4 = 0.15f;
	m_unknown8 = 0.5f;
}

// GetTransformSwitch: the game sync played for a transform between two vehicle types (0 car, 1 boat, 2 plane); 0 for a
// type to itself.
unsigned int VehicleAudioBase::GetTransformSwitch(int from, int to)
{
	// 0x00683B40: a switch on the form transformed from, then on the form transformed to
	switch (from)
	{
	case ::eDriveMode_Car:
		switch (to)
		{
		case ::eDriveMode_Plane:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Land2Air);
		case ::eDriveMode_Boat:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Land2Water);
		}
		break;
	case ::eDriveMode_Plane:
		switch (to)
		{
		case ::eDriveMode_Car:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Air2Land);
		case ::eDriveMode_Boat:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Air2Water);
		}
		break;
	case ::eDriveMode_Boat:
		switch (to)
		{
		case ::eDriveMode_Car:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Water2Land);
		case ::eDriveMode_Plane:
			return AudioGameSyncs::GetGameSync(AudioSwitch_Water2Air);
		}
		break;
	}
	return 0;
}
// The base of the per vehicle (car / boat / plane) audio: the racer, three definition nodes
// (engine, surface, param control), "enabled", the vehicle type it voices, "on ground sounds" and
// the current volume.
//
// The surface type to Wwise
// switch table is as compiled (types 2 and 0x11 share a switch, unknown types use 0x1E).

RacerCollisionListener* VehicleAudioBase::GetCollisionListener()
{
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		VehicleModel* const model = racer->GetVehicleModel(m_vehicleType);
		if (model != 0)
		{
			return model->m_pListener;
		}
	}
	return 0;
}
unsigned int VehicleAudioBase::GetAudioMaterialSwitch(unsigned int surfaceType, int& material)
{
	// 0x00683C00: each surface type tested in turn for its Wwise switch
	if (surfaceType == SurfaceType_Grass)
	{
		material = SurfaceType_Grass;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Grass);
	}
	if (surfaceType == SurfaceType_DeepGrass)
	{
		material = SurfaceType_DeepGrass;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Deep_Grass);
	}
	if (surfaceType == SurfaceType_Mud)
	{
		material = SurfaceType_Mud;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Mud);
	}
	if (surfaceType == SurfaceType_Wood)
	{
		material = SurfaceType_Wood;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Wood);
	}
	if (surfaceType == SurfaceType_Cobbles)
	{
		material = SurfaceType_Cobbles;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Cobbles);
	}
	if (surfaceType == SurfaceType_Concrete)
	{
		material = SurfaceType_Concrete;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Concrete);
	}
	if (surfaceType == SurfaceType_Seabed)
	{
		material = SurfaceType_Seabed;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Seabed);
	}
	if (surfaceType == SurfaceType_Tarmac)
	{
		material = SurfaceType_Tarmac;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Tarmac);
	}
	if (surfaceType == SurfaceType_Ice)
	{
		material = SurfaceType_Ice;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Ice);
	}
	if (surfaceType == SurfaceType_Dirt)
	{
		material = SurfaceType_Dirt;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Dirt);
	}
	if (surfaceType == SurfaceType_DirtGravel)
	{
		material = SurfaceType_DirtGravel;
		return AudioGameSyncs::GetGameSync(AudioSwitch_DirtGravel);
	}
	if (surfaceType == SurfaceType_MetalGrating)
	{
		material = SurfaceType_MetalGrating;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Metal_Grating);
	}
	if (surfaceType == SurfaceType_Metal)
	{
		material = SurfaceType_Metal;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Metal);
	}
	if (surfaceType == SurfaceType_Rock)
	{
		material = SurfaceType_Rock;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Rock);
	}
	if (surfaceType == SurfaceType_Snow)
	{
		material = SurfaceType_Snow;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Snow);
	}
	if (surfaceType == SurfaceType_SpaceRoad)
	{
		material = SurfaceType_SpaceRoad;
		return AudioGameSyncs::GetGameSync(AudioSwitch_SpaceRoad);
	}
	if (surfaceType == SurfaceType_DeepGrass2)
	{
		material = SurfaceType_DeepGrass2;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Deep_Grass);
	}
	if (surfaceType == SurfaceType_Slate)
	{
		material = SurfaceType_Slate;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Slate);
	}
	if (surfaceType == SurfaceType_Stairs)
	{
		material = SurfaceType_Stairs;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Stairs);
	}
	if (surfaceType == SurfaceType_Glass)
	{
		material = SurfaceType_Glass;
		return AudioGameSyncs::GetGameSync(AudioSwitch_Glass);
	}
	material = SurfaceType_Default;
	return AudioGameSyncs::GetGameSync(AudioSwitch_Metal);
}

unsigned int VehicleAudioBase::GetAudioMaterialGroup()
{
	return AudioGameSyncs::GetGameSync(AudioSwitch_Material);
}

float VehicleAudioBase::GetTimeInAir()
{
	if (m_vehicleType != ::eVehicleType_Car)
	{
		return 0.0f;
	}
	const CarInAir* const air = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pInAir;
	return air->m_groundTimer > 0.0f ? 0.0f : air->m_airTime;
}

unsigned int VehicleAudioBase::GetCollisionSwitch()
{
	int material = 0;
	const RacerCollisionListener* const listener = GetCollisionListener();
	const int state = static_cast<int>(listener->m_vehicleHit);
	if (state != RacerCollisionListener::kHit_Vehicle)
	{
		if (state == RacerCollisionListener::kHit_Surface)
		{
			// touching something: the material that was hit
			return GetAudioMaterialSwitch(listener->m_hitSurface, material);
		}
		if (m_landed != 0 && m_vehicleType == ::eVehicleType_Car)
		{
			return GetAudioMaterialSwitch(static_cast<unsigned int>(m_pRacer->GetSurfaceType()), material);
		}
	}
	return AudioGameSyncs::GetGameSync(AudioSwitch_Metal);
}

SeAudio_Wwise_ParamControl_InstanceNode* VehicleAudioBase::GetClosestContactPoint(unsigned int)
{
	::SeAudio_Wwise_ParamControl_DefinitionNode* const definition = static_cast<::SeAudio_Wwise_ParamControl_DefinitionNode*>(m_definitions[1].Get());
	if (definition == 0)
	{
		return 0;
	}
	return static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(definition->GetInstanceFromData(0));
}

// A parameter's name, as the vehicle's control maps it.
void VehicleAudioBase::AddParamMap(VehicleAudioParams param, const char* name)
{
	m_paramNames[param] = name;
}
// SetParam sends one vehicle parameter's value to the sound's parameter control under the
// parameter's name.

void VehicleAudioBase::SetParam(SeAudio_Wwise_ParamControl_InstanceNode* control, VehicleAudioParams param)
{
	const unsigned int index = static_cast<unsigned int>(param);
	const SlStringT<char>& row = m_paramNames[index];
	if (row.m_pData == 0 || *row.m_pData == '\0')
	{
		return;
	}
	control->SetParameter(row.AsChar(), m_paramValues[index]);
}

int VehicleAudioBase::GetNumInstances(VehicleAudioDefNodes node)
{
	const SeDefinitionNode* const definition = m_definitions[node].Get();
	if (definition != 0)
	{
		return definition->GetInstances()->GetSize();
	}
	return 0;
}

// A landing, the end of a transformation's first moments or a fresh vehicle hit picks the impact's strength
// and surface; a landing plays straight away, a hit when the retrigger timer allows.
void VehicleAudioBase::UpdateCollisions(float dt)
{
	if (m_pRacer == 0 || m_pRacer->m_control == EControlType_AI || m_pRacer->m_control == EControlType_RemoteAI)
	{
		return;
	}
	StateTimer* const timer = &m_collisionTimer;
	timer->m_fElapsed = dt + timer->m_fElapsed;
	RacerCollisionListener* const listener = GetCollisionListener();
	if (listener == 0)
	{
		return;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const contact = GetClosestContactPoint(listener->m_shuntDirection);
	if (contact == 0)
	{
		return;
	}
	const float timeInAir = GetTimeInAir();
	if (timeInAir != m_timeInAir)
	{
		if (m_timeInAir != 0.0f && timeInAir == 0.0f)
		{
			contact->SetParameter(g_AirTimeName.AsChar(), m_timeInAir);
			m_timeInAir = timeInAir;
			m_landed = 1;
		}
		else
		{
			m_timeInAir = timeInAir;
		}
	}
	int hit = listener->m_vehicleHit != RacerCollisionListener::kHit_None && listener->m_contactTime < g_VehicleAudio_ContactTimeLimit;
	if (SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running == 0)
	{
		hit = 0;
	}
	const float transformLeft = m_pRacer->m_statusController.GetTimeLeft(::status_Flippy);
	const unsigned int transforming = m_pRacer->m_statusController.m_activeStatusMask & 0x100000;
	if (((transforming != 0 && transformLeft <= 58.85f && transformLeft >= 58.8f) || (transforming == 0 && m_lastTransforming != 0)) && GetTimeInAir() <= 0.0f)
	{
		m_landed = 1;
	}
	m_lastTransforming = m_pRacer->m_statusController.m_activeStatusMask & 0x100000;
	if ((m_landed | hit) == 0 || (m_vehicleType == ::eVehicleType_Plane && (listener->m_hitMaterials & 0x200) != 0))
	{
		return;
	}
	int strength;
	if (GetCollisionThreshold(CollisionThresholds_Soft) >= static_cast<double>(listener->m_impactSpeed))
	{
		strength = 0xF;
	}
	else if (GetCollisionThreshold(CollisionThresholds_Hard) >= static_cast<double>(listener->m_impactSpeed))
	{
		strength = 0xE;
	}
	else
	{
		strength = 0xD;
	}
	contact->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Force), AudioGameSyncs::GetGameSync(strength));
	contact->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Material), GetCollisionSwitch());
	if (m_landed != 0)
	{
		contact->PlayEvent(0x18, 1);
		m_landed = 0;
		return;
	}
	if (timer->HasExpired())
	{
		contact->PlayEvent(0x16, 1);
		const float retrigger = g_VehicleAudio_CollisionRetrigger;
		timer->m_fLimit = retrigger;
		timer->m_fDuration = retrigger;
		timer->m_fElapsed = 0.0f;
	}
}

// CreateInstanceNodes: for a racer, each parent node of the map gets an instance of the definition
// named "<definition><suffix>_<index>_<game time>"; it updates once, keeps its index and,
// for the engine (0) and surface (1) sounds, uses the racer's output (channel 8 for a remote
// racer, m_control 7, 8 or 9), for the collision sounds (2) channel 5 (0xC remote). The output
// mask comes from the audio manager (it answers 1 on PC).
void VehicleAudioBase::CreateInstanceNodes(VehicleAudio_InstanceMap* map)
{
	if (m_pRacer == 0)
	{
		return;
	}
	// the count read again for each test (the original's cmp [map + 8] in the loop)
	for (unsigned int i = 0; i < map->m_parents.GetSize(); ++i)
	{
		const unsigned int seconds = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds;
		const float now = static_cast<float>(seconds) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
		char name[256];
		sprintf(name, "%s%s_%i_%f", m_definitions[map->m_definition].Get()->GetName(), g_VehicleAudio_InstanceSuffixes[map->m_suffix], i, now);
		const SePtr<SeAudio_Wwise_ParamControl_InstanceNode> node = m_definitions[map->m_definition].Get()->Instance(name, map->m_parents[i], 1);
		if (node == 0)
		{
			continue;
		}
		node->OnUpdate();
		node->m_data = i;
		if (map->m_definition == 0)
		{
			int channel = 0;
			const int control = m_pRacer->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				channel = 8;
			}
			node->SetAudioOutputControllerMask(RaceHandler::m_pWorld->m_pAudioManager->GetCtrlrMaskFromRacer(m_pRacer, channel));
		}
		else if (map->m_definition == 1)
		{
			int channel = 1;
			const int control = m_pRacer->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				channel = 8;
			}
			node->SetAudioOutputControllerMask(RaceHandler::m_pWorld->m_pAudioManager->GetCtrlrMaskFromRacer(m_pRacer, channel));
		}
		else if (map->m_definition == 2)
		{
			int channel = 5;
			const int control = m_pRacer->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				channel = 0xC;
			}
			node->SetAudioOutputControllerMask(RaceHandler::m_pWorld->m_pAudioManager->GetCtrlrMaskFromRacer(m_pRacer, channel));
		}
	}
}

// The three definitions let go.
void VehicleAudioBase::ReleaseDefinitions()
{
	for (int i = 0; i < 3; ++i)
	{
		m_definitions[i] = 0;
	}
}

VehicleAudioBase::~VehicleAudioBase()
{
	ReleaseDefinitions();
}

// The constructor: for the racer and vehicle type, three parameter-control definitions (engine,
// surface, collision) named "<character file><kind><vehicle suffix>_<index>_<game time>" and
// marked environmental; the fourteen parameter names cleared and their values zeroed.
VehicleAudioBase::VehicleAudioBase(Racer* racer, ::eVehicleTypes type) : m_pRacer(racer)
{
	m_vehicleType = type;
	m_stuntsSounded = 0;
	m_lastTransforming = 0;
	for (int i = 0; i < 3; ++i)
	{
		m_definitions[i] = SeCreateNode< ::SeAudio_Wwise_ParamControl_DefinitionNode>();
		::SeAudio_Wwise_ParamControl_DefinitionNode* const definition = static_cast<::SeAudio_Wwise_ParamControl_DefinitionNode*>(m_definitions[i].Get());
		if (definition != 0)
		{
			const unsigned int seconds = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds;
			const float now = static_cast<float>(seconds) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
			char name[256];
			sprintf(name, "%s%s%s_%i_%f", racer->m_characterName.GetFilename(), g_VehicleAudio_DefinitionKinds[i],
				g_VehicleAudio_InstanceSuffixes[type], i, now);
			definition->SetUidName(name, 1);
			definition->m_environmental = 1;
		}
	}
	m_unknown218 = 0;
	m_unknown21C = 0;
	for (int i = 0; i < 14; ++i)
	{
		m_paramNames[i].Clear();
		m_paramValues[i] = 0.0f;
	}
}

// The transformation's sound, on the engine's first instance.
void VehicleAudioBase::Transform(int from, int to)
{
	ResetVars();
	SeDefinitionNode* const engine = m_definitions[VehicleAudioDefNodes_Engine].Get();
	if (engine == 0 || engine->GetInstances()->GetSize() == 0)
	{
		return;
	}
	const SePtr<SeAudio_Wwise_ParamControl_InstanceNode> sound(engine->GetInstance(0));
	if (sound.Get() != 0)
	{
		const unsigned int state = GetTransformSwitch(from, to);
		if (state != 0)
		{
			sound->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_TRANSFORMS), state);
			sound->PlayEvent(8, 1);
		}
	}
}

// Switching the engine on or off: every instance of the engine sound definition plays its
// start event (4) or, when it is still running, its stop event (5). Racers under remote control
// (Racer::m_control 7, 8 or 9) use the other pair (6 / 7).

void VehicleAudioBase::EngineSwitch(bool on)
{
	SeDefinitionNode* const engine = m_definitions[VehicleAudioDefNodes_Engine].Get();
	if (engine == 0)
	{
		return;
	}
	const int control = m_pRacer->m_control;
	const int local = control != EControlType_AI && control != EControlType_RemoteAI &&
		control != EControlType_Remote;
	for (unsigned int i = 0; i < engine->GetInstances()->GetSize(); ++i)
	{
		// the engine definition's instances are parameter control sounds
		const SePtr<SeInstanceNode> instance(engine->GetInstance(i).Get());
		SeAudio_Wwise_ParamControl_InstanceNode* const sound = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(instance.Get());
		if (sound == 0)
		{
			continue;
		}
		if (on)
		{
			sound->PlayEvent(local ? 4 : 6, 1);
		}
		else if (sound->IsPlaying(local ? 4 : 6) != 0)
		{
			sound->PlayEvent(local ? 5 : 7, 1);
		}
	}
}

void VehicleAudioBase::PlayEngineEvent(int event, bool flag)
{
	SeDefinitionNode* const engine = m_definitions[VehicleAudioDefNodes_Engine].Get();
	if (engine == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < engine->GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_ParamControl_InstanceNode> sound(engine->GetInstance(i));
		if (sound.Get() != 0)
		{
			sound->PlayEvent(event, flag);
		}
	}
}

// One of a definition's instances; 0 when there is no such instance.
SeAudio_Wwise_ParamControl_InstanceNode* VehicleAudioBase::GetInstance(VehicleAudioDefNodes node, int index)
{
	if (index < GetNumInstances(node) && m_definitions[node].Get() != 0 && m_definitions[node]->GetInstances()->GetSize() != 0)
	{
		const SeDefinitionNode* const definition = m_definitions[node].Get();
		if (definition->GetInstance(index).Get() != 0)
		{
			return static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(definition->GetInstance(index).Get());
		}
	}
	return 0;
}

// every instance of the definition listens to the listeners in the mask
void VehicleAudioBase::SetActiveListeners(VehicleAudioDefNodes node, unsigned int listeners)
{
	const SePtr<SeDefinitionNode > definition = m_definitions[node];
	if (definition.Get() == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < definition.Get()->GetInstances()->GetSize(); ++i)
	{
		const SePtr<SeAudio_Wwise_ParamControl_InstanceNode > instance = definition.Get()->GetInstance(i);
		instance.Get()->SetActiveListeners(listeners);
	}
}

// Every sound stopped and shown again, every value back to its start.
void VehicleAudioBase::Reset()
{
	for (int node = 0; node < 3; ++node)
	{
		for (unsigned int i = 0; m_definitions[node].Get() != 0 && i < m_definitions[node]->GetInstances()->GetSize(); ++i)
		{
			SeAudio_Wwise_ParamControl_InstanceNode* const instance = GetInstance(static_cast<VehicleAudioDefNodes>(node), static_cast<int>(i));
			if (instance != 0)
			{
				instance->StopAll();
				instance->OnReset();
			}
		}
	}
	m_unknown218 = 0;
	m_unknown21C = 0;
	m_collisionTimer.m_fElapsed = 0.0f;
	m_enabled = 0;
	for (int i = 0; i < 14; ++i)
	{
		m_paramValues[i] = 0.0f;
	}
	m_timeInAir = 0.0f;
	m_volume = -1.0f;
	m_landed = 0;
	m_stuntsSounded = 0;
	ResetVars();
}

// KillSwitch: after a reset, every instance of the three sound definitions
// is shown and joins the Doppler set (0), or is hidden and leaves it (1).

void VehicleAudioBase::KillSwitch(unsigned int kill)
{
	Reset();
	for (int definition = 0; definition < 3; ++definition)
	{
		const SePtr<SeDefinitionNode>& slot = m_definitions[definition];
		for (unsigned int i = 0; slot.Get() != 0 && i < slot->GetInstances()->GetSize(); ++i)
		{
			SeAudio_Wwise_ParamControl_InstanceNode* const node = GetInstance(static_cast<VehicleAudioDefNodes>(definition), static_cast<int>(i));
			if (kill == 0)
			{
				node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				RaceHandler::m_pWorld->m_pAudioManager->AddSoundToDoppler(SePtr<SeInstanceTransformNode >(node));
			}
			else
			{
				node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				RaceHandler::m_pWorld->m_pAudioManager->RemoveSoundFromDoppler(SePtr<SeInstanceTransformNode >(node));
			}
		}
	}
}

// Every instance of the three definitions gets its update.
void VehicleAudioBase::UpdateParamControls()
{
	for (int node = 0; node < 3; ++node)
	{
		for (unsigned int i = 0; m_definitions[node].Get() != 0 && i < m_definitions[node]->GetInstances()->GetSize(); ++i)
		{
			SeAudio_Wwise_ParamControl_InstanceNode* const instance = GetInstance(static_cast<VehicleAudioDefNodes>(node), i);
			if (instance != 0)
			{
				instance->OnUpdate();
			}
		}
	}
}

void VehicleAudioBase::SetVolume(float volume)
{
	if (volume < 0.0f)
	{
		volume = 0.0f;
	}
	else if (volume > 1.0f)
	{
		volume = 1.0f;
	}
	if (volume == m_volume)
	{
		return;
	}
	m_volume = volume;

	// done through the occlusion of every instance of the three definitions
	for (int node = 0; node < 3; ++node)
	{
		const SeDefinitionNode* const definition = m_definitions[node].Get();
		for (unsigned int instance = 0; definition != 0 && instance < definition->GetInstances()->GetSize(); ++instance)
		{
			SeAudio_Wwise_ParamControl_InstanceNode* const object = GetInstance(static_cast<VehicleAudioDefNodes>(node), static_cast<int>(instance));
			SlAudio_Wwise::SetObjectObstructionAndOcclusion(object->m_gameObject, 0,
				1.0f - volume, 0.0f);
		}
	}
}

// While enabled: the param controls follow a transforming vehicle, the engine sounds go to the
// racer's output, and the engine, surface (not for the non-player controls) and collision updates
// run as their switches say.
void VehicleAudioBase::Update(float dt)
{
	if (m_enabled == 0)
	{
		return;
	}
	if (m_pRacer->GetTransformState() == 2 || m_pRacer->GetTransformState() == 3)
	{
		UpdateParamControls();
	}
	for (unsigned int i = 0; m_definitions[0].Get() != 0 && i < m_definitions[0]->GetInstances()->GetSize(); ++i)
	{
		SeAudio_Wwise_ParamControl_InstanceNode* const node = GetInstance(VehicleAudioDefNodes_Engine, i);
		if (node != 0)
		{
			Racer* const racer = m_pRacer;
			const int control = racer->m_control;
			const int channel =
				(control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote) ? 8 : 0;
			node->SetAudioOutputControllerMask(RaceHandler::m_pWorld->m_pAudioManager->GetAudioCtrlrMaskFromControllerTypeAndSoundCat(static_cast<EControlTypes>(control), channel));
		}
	}
	if (g_VehicleAudio_UpdateEngine != 0)
	{
		UpdateEngine(dt);
	}
	if (m_definitions[1].Get() != 0)
	{
		if (g_VehicleAudio_UpdateSurfaceContact != 0)
		{
			const int control = m_pRacer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
			{
				UpdateSurfaceContact(dt);
			}
		}
		if (g_VehicleAudio_UpdateCollisions != 0)
		{
			UpdateCollisions(dt);
		}
	}
}

// UpdateEngineParams: a racer under its own control (not in the control states 7, 8 or 9) that
// starts a new stunt attempt plays the barrel roll on the first engine instance; the count goes
// back to 0 when no stunt is performed. Then, for every engine instance, the first three values are
// rounded (the first down to steps of 50, or to a whole number for the vehicle type 1; the second
// to steps of 5; the third to tenths) and each one that changed is sent.
void VehicleAudioBase::UpdateEngineParams(float, float first, float second, float third)
{
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
		m_pRacer->GetIsPerformingStunt() != 0 &&
		m_pRacer->GetAttemptedStunts() != m_stuntsSounded)
	{
		SeAudio_Wwise_ParamControl_InstanceNode* const instance = GetInstance(VehicleAudioDefNodes_Engine, 0);
		if (instance != 0)
		{
			instance->PostEvent("Play_Barrel_Roll");
		}
		m_stuntsSounded = m_pRacer->GetAttemptedStunts();
	}
	if (m_pRacer->GetIsPerformingStunt() == 0)
	{
		m_stuntsSounded = 0;
	}
	for (unsigned int i = 0; m_definitions[0].Get() != 0 && i < m_definitions[0]->GetInstances()->GetSize(); ++i)
	{
		if (m_vehicleType == ::eVehicleType_Plane)
		{
			first = static_cast<float>(static_cast<int>(first));
		}
		else
		{
			first = static_cast<float>(static_cast<int>(first * kFirstStep) / kFirstStep);
		}
		third = static_cast<float>(static_cast<int>(third * kThirdStep) / kThirdStep);
		second = static_cast<float>(static_cast<int>(second * kSecondStep) / kSecondStep);
		bool firstChanged = false;
		if (first != m_paramValues[0])
		{
			m_paramValues[0] = first;
			firstChanged = true;
		}
		bool secondChanged = false;
		if (second != m_paramValues[1])
		{
			m_paramValues[1] = second;
			secondChanged = true;
		}
		bool thirdChanged = false;
		if (third != m_paramValues[2])
		{
			m_paramValues[2] = third;
			thirdChanged = true;
		}
		SeAudio_Wwise_ParamControl_InstanceNode* const instance = GetInstance(VehicleAudioDefNodes_Engine, static_cast<int>(i));
		if (instance != 0)
		{
			if (firstChanged)
			{
				SetParam(instance, VehicleAudioParams_Rpm);
			}
			if (secondChanged)
			{
				SetParam(instance, VehicleAudioParams_Velocity);
			}
			if (thirdChanged)
			{
				SetParam(instance, VehicleAudioParams_Throttle);
			}
		}
	}
}

void VehicleAudioBase::Enable()
{
	KillSwitch(0);
	m_enabled = 1;
	EngineSwitch(true);
}

void VehicleAudioBase::Disable()
{
	KillSwitch(1);
	m_enabled = 0;
	EngineSwitch(false);
}

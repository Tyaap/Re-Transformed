#include "GameEffect.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAirDust.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAirEngine.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAllStar.h"
#include "GameEffectBoat.h"
#include "Libraries/Race/Source/RacingGame/GameEffectBoost.h"
#include "Libraries/Race/Source/RacingGame/GameEffectCarTyreSmoke.h"
#include "Libraries/Race/Source/RacingGame/GameEffectImpactCollision.h"
#include "Libraries/Race/Source/RacingGame/GameEffectSurfaceCollision.h"
#include "Libraries/Race/Source/RacingGame/GameEffectTransform.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Inventory.h"
#include "ManagedParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "RacerEffects.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ServiceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "World.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlCore/Common/SlColourStatic.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/RacingGame/SurfaceType.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include "SeCore/Common/SeTickRate.h"
#include <stdio.h>
#include <string.h>

// Everything the racer shows, made when its models are there: what already exists is kept. The
// sound events, the contrails at the model's Contrail_NN nodes, the jets at its Jet_NN nodes, the
// collision effects, the dust, a car's tyre smoke, the boat and boost effects, the transform (if
// this racer has anything to show for it) and the all star effect. Then the effects of the drive
// mode the racer is in are switched on.

namespace
{
	const float kStuntEffectTime = 0.1f;
	const double kBlurTopSpeedScale = 1.25;
	// the blur's approach to the speed's, a second (the original's 0.1 and 0.01 of the way an update, 60 a second)
	const float kBlurRise = 6.3216f;
	const float kBlurFall = 0.60302f;
	const float kBlurThreshold = 0.01f;

	const char* const kNoTransformEffect = "(none)";

	const unsigned int kSmokeSurfaceCapacity = 16;
}

// the racer is kept with its inventory service
void RacerEffects::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
	if (object != 0)
	{
		m_pInventory = static_cast<Inventory*>(m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
	}
}

void RacerEffects::UpdateServicePostIntegrate(float dt)
{
	if (m_pRacer == 0)
	{
		return;
	}
	m_boost.UpdatePostIntegrate(dt);
	m_boat.UpdatePostIntegrate(dt);
	GameEffectAllStar* const allStar = m_pAllStar;
	if (allStar != 0)
	{
		allStar->UpdatePostIntegrate(dt);
	}
}

void RacerEffects::EnableLandEffects()
{
	if (m_pLandEffectCC != 0)
	{
		m_pLandEffectCC->Start(0.0f);
	}
	if (m_pLandEffectC4 != 0)
	{
		m_pLandEffectC4->Start(0.0f);
	}
	if (m_pLandEffectC8 != 0)
	{
		m_pLandEffectC8->Start(0.0f);
	}
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Start(0.0f);
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Start(0.0f);
	}
	m_boat.ToggleLandEffects(1);
	m_boost.ToggleLandEffects(1);
}

void RacerEffects::DisableLandEffects()
{
	if (m_pLandEffectCC != 0)
	{
		m_pLandEffectCC->Stop();
	}
	if (m_pLandEffectC4 != 0)
	{
		m_pLandEffectC4->Stop();
	}
	if (m_pLandEffectC8 != 0)
	{
		m_pLandEffectC8->Stop();
	}
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Stop();
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Stop();
	}
	m_boat.ToggleLandEffects(0);
	m_boost.ToggleLandEffects(0);
}

void RacerEffects::EnableWaterEffects()
{
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Start(0.0f);
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Start(0.0f);
	}
	m_boat.ToggleBoatEffects(1);
	m_boost.ToggleBoatEffects(1);
}

void RacerEffects::DisableWaterEffects()
{
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Stop();
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Stop();
	}
	m_boat.ToggleBoatEffects(0);
	m_boost.ToggleBoatEffects(0);
}

// the transformation's effect for the pair of drive modes
void RacerEffects::StartTransformEffect(eDriveMode from, eDriveMode to)
{
	GameEffectTransform* const transform = m_pTransform;
	if (transform == 0)
	{
		return;
	}
	switch (from)
	{
	case eDriveMode_Car:
		switch (to)
		{
		case eDriveMode_Plane:
			transform->TriggerTransformEffect(3);
			break;
		case eDriveMode_Boat:
			transform->TriggerTransformEffect(0);
			break;
		}
		break;
	case eDriveMode_Plane:
		switch (to)
		{
		case eDriveMode_Car:
			transform->TriggerTransformEffect(2);
			break;
		case eDriveMode_Boat:
			transform->TriggerTransformEffect(4);
			break;
		}
		break;
	case eDriveMode_Boat:
		switch (to)
		{
		case eDriveMode_Car:
			transform->TriggerTransformEffect(5);
			break;
		case eDriveMode_Plane:
			transform->TriggerTransformEffect(1);
			break;
		}
		break;
	}
}

int RacerEffects::GetMotionBlurParams(SlColourf<0, 1, 2, 3>* colour)
{
	if (colour != 0)
	{
		*colour = m_blurColour;
	}
	return m_blurOn;
}

void RacerEffects::TriggerBoostFailEffect(float time)
{
	m_boost.TriggerFail(time);
}

// a hard enough splash wets the screen (when the game shows splashes)
void RacerEffects::TriggerWaterSplashEffect(float strength, const SlSimdMath::SlVector4&)
{
	if (strength >= 1.0f && SeApp::ms_pSingleton->m_settings.m_screenSplashes != 0)
	{
		GameEffectsManager* const manager = RaceHandler::m_pWorld->m_pEffectsManager;
		manager->TriggerScreenSplash(m_pRacer, true, true);
	}
}

void RacerEffects::EnableBoostTrails(unsigned int enable)
{
	m_boost.EnableBoostTrails(enable);
}

void RacerEffects::ResetBoosteffects()
{
	m_boost.Reset();
}

void RacerEffects::InitForViewport()
{
	m_boost.InitForViewport();
	GameEffectAllStar* const allStar = m_pAllStar;
	if (allStar != 0)
	{
		allStar->InitForViewport();
	}
}

void RacerEffects::EnableAirEffects()
{
	if (m_contrails[0].Get() != 0)
	{
		m_contrails[0]->Start(1.0f);
	}
	if (m_contrails[1].Get() != 0)
	{
		m_contrails[1]->Start(1.0f);
	}
	if (m_pAirEngines[0] != 0)
	{
		m_pAirEngines[0]->Start(0.0f);
	}
	if (m_pAirEngines[1] != 0)
	{
		m_pAirEngines[1]->Start(0.0f);
	}
	if (m_pAirDust != 0 && m_pRacer != 0 && static_cast<int>(m_pRacer->m_view) >= 0)
	{
		m_pAirDust->Start(0.0f);
	}
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Start(0.0f);
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Start(0.0f);
	}
	m_boat.ToggleAirEffects(1);
	m_boost.ToggleAirEffects(1);
}

void RacerEffects::DisableAirEffects()
{
	if (m_contrails[0].Get() != 0)
	{
		m_contrails[0]->Stop();
	}
	if (m_contrails[1].Get() != 0)
	{
		m_contrails[1]->Stop();
	}
	if (m_pAirEngines[0] != 0)
	{
		m_pAirEngines[0]->Stop();
	}
	if (m_pAirEngines[1] != 0)
	{
		m_pAirEngines[1]->Stop();
	}
	if (m_pStuntEffectA != 0)
	{
		m_pStuntEffectA->Stop();
	}
	if (m_pStuntEffectB != 0)
	{
		m_pStuntEffectB->Stop();
	}
	if (m_pAirDust != 0 && m_pRacer != 0 && static_cast<int>(m_pRacer->m_view) >= 0)
	{
		m_pAirDust->Stop();
	}
	if (m_pCollisionSparks != 0)
	{
		m_pCollisionSparks->Stop();
	}
	if (m_pCollisionImpact != 0)
	{
		m_pCollisionImpact->Stop();
	}
	m_aircraftSplashCreated = 0;
	m_boat.ToggleAirEffects(0);
	m_boost.ToggleAirEffects(0);
}

// the old mode's effects stop and the new mode's start
void RacerEffects::EffectsTransform(eDriveMode to, eDriveMode from)
{
	switch (from)
	{
	case eDriveMode_Car:
		DisableLandEffects();
		break;
	case eDriveMode_Plane:
		DisableAirEffects();
		break;
	case eDriveMode_Boat:
		DisableWaterEffects();
		break;
	}
	switch (to)
	{
	case eDriveMode_Car:
		EnableLandEffects();
		break;
	case eDriveMode_Plane:
		EnableAirEffects();
		break;
	case eDriveMode_Boat:
		EnableWaterEffects();
		break;
	}
}

void RacerEffects::DoRespot()
{
	if (m_contrails[0].Get() != 0)
	{
		m_contrails[0]->Respot();
	}
	if (m_contrails[1].Get() != 0)
	{
		m_contrails[1]->Respot();
	}
	m_boat.Reset();
	m_boost.Reset();
}

// in the air the stunt effects follow the racer's stunts; the motion blur follows the speed
// (rising faster than it falls) and the boat and boost effects update
void RacerEffects::UpdateEffects(float dt)
{
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_models[eVehicleType_Plane].m_pEntity.Get() == 0 || racer->m_models[eVehicleType_Car].m_pEntity.Get() == 0)
	{
		return;
	}
	if (racer->m_driveMode == eDriveMode_Plane)
	{
		GameEffect* const stuntA = m_pStuntEffectA;
		if (racer->GetIsPerformingStunt() != 0)
		{
			if (stuntA == 0 || !stuntA->m_isActive)
			{
				if (m_pStuntEffectA != 0)
				{
					m_pStuntEffectA->Start(kStuntEffectTime);
				}
				if (m_pStuntEffectB != 0)
				{
					m_pStuntEffectB->Start(kStuntEffectTime);
				}
			}
		}
		else if (stuntA != 0 && stuntA->m_isActive)
		{
			stuntA->Stop();
			if (m_pStuntEffectB != 0)
			{
				m_pStuntEffectB->Stop();
			}
		}
		m_pSplashFizz = 0;
		m_pLargeSplash = 0;
		m_pWaterSplash = 0;
	}
	float speed = m_pRacer->GetVehicleSpeedMps();
	const float topSpeed = static_cast<float>(m_pRacer->m_topSpeed * static_cast<double>(kMphToMetresPerSecond));
	const float blurSpeed = static_cast<float>(topSpeed * kBlurTopSpeedScale);
	if (0.0f > speed)
	{
		speed = 0.0f;
	}
	const float target = speed / blurSpeed;
	float* const blur = &m_blurColour[0];
	const float rate = SeTickRate::FractionPerSecond(blur[0] < target ? kBlurRise : kBlurFall, dt);
	const float value = target * rate + (1.0f - rate) * blur[0];
	blur[0] = value;
	blur[1] = value;
	blur[2] = value;
	m_blurOn = value > kBlurThreshold;
	m_boat.Update(dt);
	m_boost.Update(dt);
}

void RacerEffects::UpdateService(float dt)
{
	if (m_pRacer != 0)
	{
		UpdateEffects(dt);
	}
}

// the boat and boost effects go, then the effect nodes leave the graph and are released
void RacerEffects::DestroyEffects()
{
	m_boat.Destroy();
	m_boost.Destroy();
	if (m_contrails[0].Get() != 0)
	{
		m_contrails[0]->RemoveFromGraph(1);
	}
	if (m_contrails[1].Get() != 0)
	{
		m_contrails[1]->RemoveFromGraph(1);
	}
	if (m_contrails[0].Get() != 0)
	{
		m_contrails[0]->RemoveFromGraph(1);
	}
	m_contrails[0] = static_cast<SeInstanceNodeVapourTrail*>(0);
	if (m_contrails[1].Get() != 0)
	{
		m_contrails[1]->RemoveFromGraph(1);
	}
	m_contrails[1] = static_cast<SeInstanceNodeVapourTrail*>(0);
	m_contrailDefinition = static_cast<SeDefinitionNodeVapourTrail*>(0);
	m_pAirDust = 0;
	m_pAirEngines[0] = 0;
	m_pAirEngines[1] = 0;
	m_pStuntEffectA = 0;
	m_pStuntEffectB = 0;
	m_pLandEffectCC = 0;
	if (m_graphNode6C.Get() != 0)
	{
		if (m_graphNode6C->GetParent().Get() != 0)
		{
			m_graphNode6C->RemoveFromGraph(1);
		}
		m_graphNode6C = static_cast<SeGraphNode*>(0);
	}
	m_node64 = static_cast<SeNodeBase*>(0);
	if (m_pAircraftWake.Get() != 0)
	{
		m_pAircraftWake->RemoveFromGraph(1);
		m_pAircraftWake = static_cast<SeInstanceTransformNode*>(0);
	}
	m_pSplashFizz = 0;
	m_pLargeSplash = 0;
	m_pWaterSplash = 0;
}

// The wake's node is made when first wanted and goes under the world's effects node.
void RacerEffects::CreateAircraftWake()
{
	if (m_pAircraftWake.Get() == 0)
	{
		m_pAircraftWake = SeCreateNode<SeInstanceTransformNode>();
	}
	if ((m_pAircraftWake.Get()->m_nodeFlags & SeNodeBaseFlag_InGraph) == 0)
	{
		const SePtr<SeInstanceTransformNode> effects(RaceHandler::m_pWorld->m_pEffectsManager->m_effectsNode);
		const SePtr<SeGraphNode> wake(m_pAircraftWake.Get());
		effects.Get()->AddChildTail(wake);
	}
}

// The members construct themselves: the node references start empty, then the two managed particle
// systems, the boost and the boat effects.
RacerEffects::RacerEffects()
{
	m_unknown84 = 0.0f;
	m_unknown80 = 0.0f;
	m_initialised = 0;
	m_pRacer = 0;
	m_unknown1C = 0;
	m_contrails[0] = static_cast<SeInstanceNodeVapourTrail*>(0);
	m_contrails[1] = static_cast<SeInstanceNodeVapourTrail*>(0);
	m_pAirDust = 0;
	m_blurColour = SlColourf<0, 1, 2, 3>(0.0f, 0.12f, 0.4f, 0.0f);
	m_pAirEngines[0] = 0;
	m_pAirEngines[1] = 0;
	m_pStuntEffectA = 0;
	m_pStuntEffectB = 0;
	m_pLandEffectC4 = 0;
	m_pLandEffectC8 = 0;
	m_pLandEffectCC = 0;
	m_pCollisionSparks = 0;
	m_pCollisionImpact = 0;
	m_pInventory = 0;
	m_pTransform = 0;
	m_pAllStar = 0;
	m_blurOn = 0;
	m_unknown74 = 0;
	m_nodeA0 = static_cast<SeNodeBase*>(0);
	m_pSplashFizz = 0;
	m_pLargeSplash = 0;
	m_pWaterSplash = 0;
	m_aircraftSplashCreated = 0;
}

void RacerEffects::InitEffects()
{
	if (m_pRacer == 0)
	{
		return;
	}
	SeInstanceTransformNode* const mainEntity = m_pRacer->m_models[eVehicleType_Plane].m_pEntity.Get();
	SeInstanceTransformNode* const rootEntity = m_pRacer->m_models[eVehicleType_Car].m_pEntity.Get();
	if (mainEntity == 0 || rootEntity == 0)
	{
		return;
	}

	m_playSplashes = SlAudio_Wwise::GetIDFromString("Play_Splashes");
	m_playWaterSurfaces = SlAudio_Wwise::GetIDFromString("Play_WaterSurfaces");
	m_stopWaterSurfaces = SlAudio_Wwise::GetIDFromString("Stop_WaterSurfaces");

	for (unsigned int i = 0; i < 2; ++i)
	{
		if (m_contrails[i].Get() == 0)
		{
			char name[64];
			sprintf_s(name, sizeof(name), "%s%02d", "Contrail_", i + 1);
			const SePtr<SeInstanceTransformNode> locator = mainEntity->FindFirstDecendantByTag(name);
			if (m_contrailDefinition.Get() == 0)
			{
				m_contrailDefinition = SeCreateNode<SeDefinitionNodeVapourTrail>();
			}
			const SePtr<SeInstanceTransformNode> effectsNode = RaceHandler::m_pWorld->m_pEffectsManager->m_effectsNode;
			const SePtr<SeInstanceNodeVapourTrail> trail = m_contrailDefinition->Instance(0, effectsNode.Get(), 1);
			trail->m_colour = SlColourStatic<SlColourRGBA>::GREY.m_packed;
			trail->m_pRacer = m_pRacer;
			trail->Attach(effectsNode.Get(), locator.Get(), 0);
			m_contrails[i] = trail;
			if (m_contrails[i].Get() != 0)
			{
				m_contrails[i]->SetMaterial("materials/genericfx/slipstream_constant.dae:slipstream_constant.material");
			}
		}
	}

	for (unsigned int i = 0; i < 2; ++i)
	{
		if (m_pAirEngines[i] == 0)
		{
			char name[64];
			sprintf_s(name, sizeof(name), "%s%02d", "Jet_", i + 1);
			SePtr<SeNodeBase> found;
			found = SeApp::ms_pSingleton->FindNodeByName(name, 1, 1);
			const SePtr<SeInstanceNode> jet = mainEntity->FindFirstDecendantByTag(name);
			GameEffectAirEngine* const engine = new (16) GameEffectAirEngine();
			engine->m_pRacer = m_pRacer;
			engine->OnInstance2(jet.Get(), "EmDefVParticleSystem_AirEngine01", "EmDefVParticleSystem_AirBoost01", "EmDefVParticleSystem_Boost_Local01", 1);
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(engine);
			engine->Stop();
			m_pAirEngines[i] = engine;
		}
	}

	if (m_pCollisionSparks == 0)
	{
		GameEffectSurfaceCollision* const sparks = new (16) GameEffectSurfaceCollision();
		m_pCollisionSparks = sparks;
		sparks->OnInstance2(RaceHandler::m_pTrack->m_pEffectsNode, "EmDefVParticleSystem_COLIS_SPARKS_01", 1);
		m_pCollisionSparks->m_pRacer = m_pRacer;
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pCollisionSparks);
		m_pCollisionSparks->Stop();
	}
	else
	{
		m_pCollisionSparks->Init();
	}
	if (m_pCollisionImpact == 0)
	{
		GameEffectImpactCollision* const impact = new (16) GameEffectImpactCollision();
		m_pCollisionImpact = impact;
		impact->OnInstance2(RaceHandler::m_pTrack->m_pEffectsNode, "EmDefVParticleSystem_COLIS_IMPACT_01", 1);
		m_pCollisionImpact->m_pRacer = m_pRacer;
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pCollisionImpact);
		m_pCollisionImpact->Stop();
	}
	else
	{
		m_pCollisionImpact->Init();
	}

	SlSimdMath::SlVector4 dustPosition;
	SlSimdMath::SlVec(0.0f, 0.0f, -5.0f, 0.0f).Store(dustPosition);
	if (m_pAirDust == 0)
	{
		GameEffectAirDust* const dust = new (16) GameEffectAirDust();
		dust->OnInstance(RaceHandler::m_pTrack->m_pEffectsNode, "EmDefVParticleSystem_AirDust01", 0, 1);
		dust->SetParticleSystemWorldTransform(dustPosition, 0);
		dust->m_pRacer = m_pRacer;
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(dust);
		dust->Stop();
		m_pAirDust = dust;
		dust->m_velocityMode = 1;
		dust->SetModifierMinMax(0, 20.0f, 50.0f, 0.5f, 2.0f);
		dust->m_lifeMode = 1;
		dust->SetModifierMinMax(1, 20.0f, 50.0f, 2.0f, 1.0f);
		dust->m_spawnMode = 1;
		dust->SetModifierMinMax(3, 20.0f, 50.0f, 0.1f, 2.0f);
	}

	// only a car has a body at its first model
	if (m_pRacer->m_models[eVehicleType_Car].m_pBody != 0 && m_pLandEffectCC == 0)
	{
		GameEffectCarTyreSmoke* const smoke = new (16) GameEffectCarTyreSmoke();
		smoke->SetModifierMinMax(0, 5.0f, 15.0f, 0.5f, 1.0f);
		smoke->InstanceSystem(static_cast<SeInstanceNode*>(rootEntity->GetParent().Get()), "EmDefVParticleSystem_SurfaceTypes_HD", "EmDefVParticleEmitter_SurfaceTypes_HD", 4);
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Tarmac;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.0f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.0f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Mud;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.0f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.5f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Grass;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.25f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.5f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Concrete;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.75f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.5f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_DirtGravel;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.5f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.5f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Wood;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.75f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.0f;
			++smoke->m_surfaceCount;
		}
		if (smoke->m_surfaceCount < kSmokeSurfaceCapacity)
		{
			smoke->m_surfaces[smoke->m_surfaceCount].m_hash = SurfaceType_Seabed;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetU = 0.5f;
			smoke->m_surfaces[smoke->m_surfaceCount].m_offsetV = 0.0f;
			++smoke->m_surfaceCount;
		}
		smoke->m_pRacer = m_pRacer;
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(smoke);
		m_pLandEffectCC = smoke;
	}

	m_boat.Init(m_pRacer);
	m_boost.Init(m_pRacer);
	m_boost.EnableBoostTrails(1);
	m_initialised = 1;

	switch (m_pRacer->m_driveMode)
	{
	case eDriveMode_Car:
		EnableLandEffects();
		break;
	case eDriveMode_Plane:
		EnableAirEffects();
		break;
	case eDriveMode_Boat:
		EnableWaterEffects();
		break;
	}

	if (m_pTransform == 0)
	{
		RacerInfo* const info = m_pRacer->m_pRacerInfo;
		bool hasTransformEffect = false;
		if (strcmp(info->m_pTransformMeshEffectObject, kNoTransformEffect) != 0)
		{
			hasTransformEffect = true;
		}
		const char* const* other = info->m_pTransformParticleEffectObjects;
		for (int left = 3; left != 0; --left, ++other)
		{
			if (strcmp(*other, kNoTransformEffect) != 0)
			{
				hasTransformEffect = true;
			}
		}
		if (hasTransformEffect)
		{
			m_pTransform = new (16) GameEffectTransform(info);
			m_pTransform->m_pRacer = m_pRacer;
			m_pTransform->Init();
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pTransform);
		}
	}

	CreateAircraftWake();

	if (m_pAllStar == 0)
	{
		m_pAllStar = new (16) GameEffectAllStar();
		m_pAllStar->m_pRacer = m_pRacer;
		const RacerInfo* info = m_pRacer->m_pRacerInfo;
		m_pAllStar->m_colourMul[0] = info->m_allStarEffectColourMulR;
		m_pAllStar->m_colourMul[1] = info->m_allStarEffectColourMulG;
		m_pAllStar->m_colourMul[2] = info->m_allStarEffectColourMulB;
		m_pAllStar->m_colourMul[3] = info->m_allStarEffectColourMulA;
		info = m_pRacer->m_pRacerInfo;
		m_pAllStar->m_colourAdd[0] = info->m_allStarEffectColourAddR;
		m_pAllStar->m_colourAdd[1] = info->m_allStarEffectColourAddG;
		m_pAllStar->m_colourAdd[2] = info->m_allStarEffectColourAddB;
		m_pAllStar->m_colourAdd[3] = info->m_allStarEffectColourAddA;
		m_pAllStar->Init();
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pAllStar);
	}

	switch (m_pRacer->GetRacerTransformService()->m_model)
	{
	case eVehicleType_Boat:
		DisableLandEffects();
		DisableAirEffects();
		if (m_pCollisionSparks != 0)
		{
			m_pCollisionSparks->Start(0.0f);
		}
		if (m_pCollisionImpact != 0)
		{
			m_pCollisionImpact->Start(0.0f);
		}
		m_boat.ToggleBoatEffects(1);
		m_boost.ToggleBoatEffects(1);
		break;
	case eVehicleType_Plane:
		DisableLandEffects();
		if (m_pCollisionSparks != 0)
		{
			m_pCollisionSparks->Stop();
		}
		if (m_pCollisionImpact != 0)
		{
			m_pCollisionImpact->Stop();
		}
		m_boat.ToggleBoatEffects(0);
		m_boost.ToggleBoatEffects(0);
		EnableAirEffects();
		break;
	case eVehicleType_Car:
	default:
		DisableAirEffects();
		if (m_pCollisionSparks != 0)
		{
			m_pCollisionSparks->Stop();
		}
		if (m_pCollisionImpact != 0)
		{
			m_pCollisionImpact->Stop();
		}
		m_boat.ToggleBoatEffects(0);
		m_boost.ToggleBoatEffects(0);
		EnableLandEffects();
		break;
	}
}

// The all-star effects stop: nothing to do.
void RacerEffects::DisableAllStarEffects()
{
}

// The effects are destroyed; the members go with the destructor, in reverse order.
RacerEffects::~RacerEffects()
{
	DestroyEffects();
}

void RacerEffects::InitialiseService()
{
	if (m_pRacer != 0)
	{
		InitEffects();
	}
}

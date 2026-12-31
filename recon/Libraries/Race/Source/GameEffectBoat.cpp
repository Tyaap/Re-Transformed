// A racer's boat effects: the water trail, the exhaust and spray jets, the drift spray, two
// ripples (each placed under a spray node) and the managed splashes (small, large and the trail
// burst) triggered on landing after a jump.
#include "Libraries/Water/Common/ClassWaterCallback.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "GameEffectBoat.h"
#include "Libraries/Race/Source/RacingGame/GameEffectBoatWaterDriftSpray.h"
#include "Libraries/Race/Source/RacingGame/GameEffectBoatWaterJet.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "ManagedParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/WaterTrailTypes.h"
#include "World.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "VehicleAudioTweaks.h"
#include <new>

namespace
{
	// a ripple sits a quarter of a metre above the water
	const SlSimdConst::Vec4 kRippleLift = { { 0.25f, 0.25f, 0.25f, 0.25f } };

	// the shortest air time that splashes on landing (a float limit compared as a double)
	const double kMinSplashAirTime = 0.1f;

	// a jet keeps this share of its size while the racer boosts
	const float kJetBoostMinimum = 0.65f;
	const unsigned int kBoostMask = 0x40000;

	// the managed splashes' scale and life
	const float kSplashScale = 4.0f;
	const float kSplashLife = 2.0f;
}

void GameEffectBoat::Reset()
{
	m_airTime = 0.0f;
}

// The managed splashes update first. While the racer is a boat, its trail updates and the time
// in the air adds up; landing after more than 0.1 s triggers the small (up to 0.7 s) or large
// splashes and the trail burst, and a screen splash after more than a second. Each ripple whose
// spray node is set is then placed on the water below the node (when the water there is between
// 0.5 and 2 deep) and spawns only while it is.
void GameEffectBoat::Update(float dt)
{
	m_smallSplashes[0].Update(dt);
	m_smallSplashes[1].Update(dt);
	m_splashes[0].Update(dt);
	m_splashes[1].Update(dt);
	m_trail.Update(dt);
	if (m_pRacer->m_driveMode != eDriveMode_Boat)
	{
		m_airTime = 0.0f;
	}
	else
	{
		const BoatPhysics* const boat = static_cast<const BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody);
		if (boat != 0)
		{
			// not in the original: the trail emits at every tick (with the world's effects): an emit moves the
			// cross-section under way with the hull and leaves a new one once it has strayed far enough (by distance,
			// turn and fade: WaterTrail::OnUpdateBoatTrail), so the rows keep their spacing; the water's time moves on at each
			// physics step (WaterManager::OnPreIntergrate), the head carried between emits by the frame's offset
			// (WaterTrail_BuildMesh)
			if (m_pWaterTrail != 0)
			{
				m_pWaterTrail->Update(boat, dt);
			}
			if (boat->m_pInAir->m_state == BoatInAir::kState_Airborne)
			{
				m_airTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
			else if (boat->m_pInAir->m_state == BoatInAir::kState_OnWater || boat->m_pInAir->m_state == BoatInAir::kState_Submerged)
			{
				if (m_airTime > kMinSplashAirTime)
				{
					if (m_airTime > 0.7f)
					{
						m_splashes[0].Trigger(0);
						m_splashes[1].Trigger(0);
					}
					else
					{
						m_smallSplashes[0].Trigger(0);
						m_smallSplashes[1].Trigger(0);
					}
					m_trail.Trigger(0);
					if (m_airTime > 1.0f && SeApp::ms_pSingleton->m_settings.m_screenSplashes != 0)
					{
						RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(m_pRacer, true, true);
					}
				}
				m_airTime = 0.0f;
			}
		}
	}

	WaterSurfaceProperties first(1);
	WaterSurfaceProperties second(1);
	WaterSurfaceProperties* properties[2] = { &first, &second };
	// the depths to test at (the water's surface for both points), as SlSimdFloat values
	static const SlSimdMath::SlSimdFloat s_depths[2] = { 0.0f, 0.0f };
	SlSimdMath::SlVector4 points[2];
	unsigned int count = 0;
	bool any = false;
	for (int i = 0; i < 2; ++i)
	{
		const SeInstanceTransformNode* const node = m_sprayNodes[i].Get();
		if (m_pRipples[i] != 0 && node != 0 && m_pRipples[i]->m_isActive)
		{
			points[count] = node->m_world.row[3];
			(SlSimdMath::SlVec(points[count]) - SlSimdMath::SlVec(g_SlVector4_YAxis)).Store(points[count]);
			++count;
			any = true;
		}
	}
	if (!any)
	{
		return;
	}
	Racer::GetWaterProperties2(points, s_depths, properties, count);
	unsigned int at = 0;
	for (int i = 0; i < 2; ++i)
	{
		bool placed = false;
		if (any)
		{
			const WaterSurfaceProperties* const water = properties[at];
			if (water->m_found != 0)
			{
				const float depth = water->m_depth;
				if (depth > 0.5f && depth < 2.0f)
				{
					const SlSimdMath::SlVec lift = SlSimdMath::ConstantAt(&kRippleLift);
					lift.Store(points[at]);
					(lift * SlSimdMath::SlVec(g_SlVector4_YAxis) + water->m_surface).Store(points[at]);
					if (m_ripplePlaced[i] == 0)
					{
						// uncapped (not in the original game): it stayed where it was last placed; drawn at the boat at
						// once, not slid there
						SeWindowManager_SnapTree(m_pRipples[i]->GetSystem()->Get());
					}
					m_pRipples[i]->SetParticleSystemWorldTransform(points[at], 0);
					placed = true;
				}
			}
			++at;
		}
		if (placed)
		{
			m_pRipples[i]->SetSpawnModifier(*m_pRipples[i]->GetSystem(), 1.0f, -1);
		}
		else
		{
			m_pRipples[i]->SetSpawnModifier(*m_pRipples[i]->GetSystem(), 0.0f, -1);
		}
		m_ripplePlaced[i] = placed ? 1 : 0;
	}
}

// Switching the effects on starts the jets, the drift spray and the ripples and lets the trail
// emit; switching them off stops them, and the trail stops emitting and ends its segment on the
// render thread.
void GameEffectBoat::ToggleBoatEffects(unsigned int on)
{
	m_ripplePlaced[0] = 0;
	m_ripplePlaced[1] = 0;
	if (on == 0)
	{
		if (m_pExhaust != 0)
		{
			m_pExhaust->Stop();
		}
		if (m_pSpray != 0)
		{
			m_pSpray->Stop();
		}
		if (m_pDriftSpray != 0)
		{
			m_pDriftSpray->Stop();
		}
		WaterTrail* const trail = m_pWaterTrail;
		if (trail != 0)
		{
			trail->m_emitting = false;
			QueueClassWaterTask(WaterManager::ms_pSE_RTTI_SINGLETON, trail, &WaterTrail::OnHide);
		}
		if (m_pRipples[0] != 0)
		{
			m_pRipples[0]->Stop();
		}
		if (m_pRipples[1] != 0)
		{
			m_pRipples[1]->Stop();
		}
	}
	else
	{
		if (m_pExhaust != 0)
		{
			m_pExhaust->Start(0.0f);
		}
		if (m_pSpray != 0)
		{
			m_pSpray->Start(0.0f);
		}
		if (m_pDriftSpray != 0)
		{
			m_pDriftSpray->Start(0.0f);
		}
		if (m_pWaterTrail != 0)
		{
			m_pWaterTrail->m_emitting = true;
		}
		if (m_pRipples[0] != 0)
		{
			m_pRipples[0]->Start(0.0f);
		}
		if (m_pRipples[1] != 0)
		{
			m_pRipples[1]->Start(0.0f);
		}
	}
}

// The splash entities come out of the graph and every effect goes; the drift spray pointer is
// left as it was.
void GameEffectBoat::Destroy()
{
	m_initialised = 0;
	if (m_pSplashEntity.Get() != 0)
	{
		m_pSplashEntity.Get()->RemoveFromGraph(1);
		m_pSplashEntity = static_cast<SeInstanceEntityNode*>(0);
	}
	if (m_pSmallSplashEntity.Get() != 0)
	{
		m_pSmallSplashEntity.Get()->RemoveFromGraph(1);
		m_pSmallSplashEntity = static_cast<SeInstanceEntityNode*>(0);
	}
	m_splashes[0].Shutdown();
	m_splashes[1].Shutdown();
	m_smallSplashes[0].Shutdown();
	m_smallSplashes[1].Shutdown();
	m_trail.Shutdown();
	m_sprayNodes[0] = static_cast<SeInstanceTransformNode*>(0);
	m_sprayNodes[1] = static_cast<SeInstanceTransformNode*>(0);
	m_pExhaust = 0;
	m_pSpray = 0;
	m_pRipples[0] = 0;
	m_pRipples[1] = 0;
	if (m_pWaterTrail != 0)
	{
		m_pWaterTrail->Destroy();
	}
	m_pWaterTrail = 0;
}

GameEffectBoat::GameEffectBoat()
{
	m_initialised = 0;
	m_pRacer = 0;
	m_pExhaust = 0;
	m_pSpray = 0;
	m_pDriftSpray = 0;
	m_pWaterTrail = 0;
	m_pRipples[0] = 0;
	m_pRipples[1] = 0;
	m_ripplePlaced[0] = 0;
	m_ripplePlaced[1] = 0;
	m_pSmallSplashEntity = static_cast<SeInstanceEntityNode*>(0);
	m_pSplashEntity = static_cast<SeInstanceEntityNode*>(0);
	m_airTime = 0.0f;
}

GameEffectBoat::~GameEffectBoat()
{
	m_pRacer = 0;
}

// The effects are made once per racer (a second call only clears the air time), all under the
// boat model's entity: the spray jets follow the "Spray_02" / "Spray_01" nodes, the exhaust the
// "Exhaust_01" node and the drift spray switches between the two spray nodes; jets and drift
// spray keep at least 0.65 of their size while the racer boosts (boost mask 0x40000). The water
// trail comes from the render allocator, the two ripples sit under the track's effects node, and
// the splash entities are instanced under the boat with their transform flag 1 set. The managed
// splashes (scale 4, life 2, no offset or velocity) are the large splash and the water splash, their
// small versions, and the trail burst. Every effect starts stopped and is handed to the world's
// effects manager.
void GameEffectBoat::Init(Racer* racer)
{
	m_pRacer = racer;
	if (m_initialised != 0)
	{
		m_airTime = 0.0f;
		return;
	}
	SeInstanceTransformNode* const boat = racer->m_models[eVehicleType_Boat].m_pEntity.Get();
	if (boat == 0)
	{
		return;
	}
	m_sprayNodes[0] = SePtr<SeInstanceTransformNode >(boat->FindFirstDecendantByTag("Spray_02"));
	m_sprayNodes[1] = SePtr<SeInstanceTransformNode >(boat->FindFirstDecendantByTag("Spray_01"));

	if (m_pSpray == 0)
	{
		m_pSpray = new (16) GameEffectBoatWaterJet();
		m_pSpray->OnInstance(boat, "EmDefVParticleSystem_Spray02", 0, 1);
		m_pSpray->SetAttachEmitter(0, m_sprayNodes[0].Get());
		m_pSpray->SetAttachEmitter(1, m_sprayNodes[1].Get());
		m_pSpray->m_pRacer = m_pRacer;
		m_pSpray->m_boostMinimum = kJetBoostMinimum;
		m_pSpray->m_boostMask = kBoostMask;
		m_pSpray->Stop();
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pSpray);
	}
	if (m_pExhaust == 0)
	{
		const SePtr<SeInstanceTransformNode > exhaust(static_cast<SeInstanceTransformNode*>(boat->FindFirstDecendantByTag("Exhaust_01").Get()));
		m_pExhaust = new (16) GameEffectBoatWaterJet();
		m_pExhaust->OnInstance(boat, "EmDefParticleSystem_BoatExhaust01", 0, 1);
		m_pExhaust->SetAttachEmitter(0, exhaust.Get());
		m_pExhaust->m_pRacer = m_pRacer;
		m_pExhaust->Stop();
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pExhaust);
	}
	if (m_pDriftSpray == 0)
	{
		m_pDriftSpray = new (16) GameEffectBoatWaterDriftSpray();
		m_pDriftSpray->OnInstance(boat, "SeDefinitionParticleSystem_BoatDrift_WATER", 0, 1);
		m_pDriftSpray->SetAnchor(0, m_sprayNodes[0].Get());
		m_pDriftSpray->SetAnchor(1, m_sprayNodes[1].Get());
		m_pDriftSpray->m_pRacer = m_pRacer;
		m_pDriftSpray->m_boostMask = kBoostMask;
		m_pDriftSpray->Stop();
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pDriftSpray);
	}
	if (m_pWaterTrail == 0)
	{
		void* const memory = g_SlRenderAllocator.Alloc(sizeof(WaterTrail), 16);
		m_pWaterTrail = new (memory) WaterTrail(0);
	}
	for (int i = 0; i < 2; ++i)
	{
		if (m_pRipples[i] == 0)
		{
			SeInstanceNode* const parent = RaceHandler::m_pTrack->m_pEffectsNode.Get();
			GameEffectParticleSystem* const ripple = new (16) GameEffectParticleSystem();
			m_pRipples[i] = ripple;
			ripple->OnInstance(parent, "SeDefinitionParticleSystem_WaterRipples_01", 0, 1);
			m_pRipples[i]->m_pRacer = m_pRacer;
			m_pRipples[i]->Stop();
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pRipples[i]);
		}
	}

	SlSimdMath::SlVector4 still;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(still);
	if (m_splashes[0].m_pSystem.Get() == 0 && m_splashes[1].m_pSystem.Get() == 0)
	{
		SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
			SlStringIdHash<82>::Calc("assets/default/genericfx/scenes/watersplash_entity.mb:se_entity_watersplash.model", kFnvOffsetBasis)).Get();
		if (definition != 0)
		{
			m_pSplashEntity = SePtr<SeInstanceEntityNode>(static_cast<SeInstanceEntityNode*>(
				definition->Instance(0, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get(), 1).Get()));
			m_pSplashEntity.Get()->m_bInheritTransforms = 1;
		}
		m_splashes[0].Initialise(m_pRacer, SlStringIdHash<42>::Calc("SeDefinitionParticleSystem_LargeSplash_02", kFnvOffsetBasis), kSplashScale, kSplashLife,
			still, still, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get());
		m_splashes[1].Initialise(m_pRacer, SlStringIdHash<43>::Calc("SeDefinitionParticleSystemNode_WaterSplash", kFnvOffsetBasis), kSplashScale,
			kSplashLife, still, still, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get());
	}
	if (m_smallSplashes[0].m_pSystem.Get() == 0 && m_smallSplashes[1].m_pSystem.Get() == 0)
	{
		SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
			SlStringIdHash<92>::Calc("assets/default/genericfx/scenes/watersplashsmall_entity.mb:se_entity_watersplashsmall.model", kFnvOffsetBasis)).Get();
		if (definition != 0)
		{
			m_pSmallSplashEntity = SePtr<SeInstanceEntityNode>(static_cast<SeInstanceEntityNode*>(
				definition->Instance(0, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get(), 1).Get()));
			m_pSmallSplashEntity.Get()->m_bInheritTransforms = 1;
		}
		m_smallSplashes[0].Initialise(m_pRacer, SlStringIdHash<48>::Calc("SeDefinitionParticleSystem_LargeSplash_02_Small", kFnvOffsetBasis), kSplashScale, kSplashLife,
			still, still, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get());
		m_smallSplashes[1].Initialise(m_pRacer, SlStringIdHash<48>::Calc("SeDefinitionParticleSystemNode_WaterSplashSmall", kFnvOffsetBasis), kSplashScale, kSplashLife,
			still, still, m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get());
	}
	if (m_trail.m_pSystem.Get() == 0)
	{
		m_trail.Initialise(m_pRacer, SlStringIdHash<42>::Calc("SeDefinitionParticleSystemNode_WaterTrail", kFnvOffsetBasis), kSplashScale, kSplashLife, still, still,
			m_pRacer->m_models[eVehicleType_Boat].m_pEntity.Get());
	}
	m_initialised = 1;
}

void GameEffectBoat::ToggleAirEffects(unsigned int)
{
}

void GameEffectBoat::ToggleLandEffects(unsigned int)
{
}

void GameEffectBoat::UpdatePostIntegrate(float)
{
}

#include "GameEffectAirEngine.h"
#include "GameEffectParticleSystem.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The jet exhaust of a plane: the primary flame (the base's particle system) and two boost systems
//. The intensity setters drive the systems' colour, life, spawn rate and scale modifiers.

void GameEffectAirEngine::PrimaryEngineSetIntensity(float intensity, float boost)
{
	SeInstanceParticleSystemNode* const primary = m_pParticleInstance;
	const float brightness = (boost * boost + 1.0f) * 0.5f;
	GameEffectParticleSystem::SetColourModifier(primary, brightness, brightness, brightness, intensity, -1);
	if (intensity < 0.01f)
	{
		GameEffectParticleSystem::SetSpawnModifier(m_pParticleInstance, 0.0f, -1);
		return;
	}
	GameEffectParticleSystem::SetLifeModifier(m_pParticleInstance, intensity, -1);
	GameEffectParticleSystem::SetSpawnModifier(m_pParticleInstance, intensity + 1.0f + boost, -1);
	GameEffectParticleSystem::SetScaleModifier(m_pParticleInstance, boost * 0.75f + 0.5f, -1);
}

void GameEffectAirEngine::BoostEngineSetIntensity(float intensity)
{
	GameEffectParticleSystem::SetColourModifier(m_boostSystems[0], 1.0f, 1.0f, 1.0f, intensity, -1);
	GameEffectParticleSystem::SetColourModifier(m_boostSystems[1], 1.0f, 1.0f, 1.0f, intensity, -1);
	if (intensity < 0.01f)
	{
		GameEffectParticleSystem::SetSpawnModifier(m_boostSystems[0], 0.0f, -1);
		GameEffectParticleSystem::SetSpawnModifier(m_boostSystems[1], 0.0f, -1);
		return;
	}
	GameEffectParticleSystem::SetLifeModifier(m_boostSystems[0], intensity, -1);
	GameEffectParticleSystem::SetLifeModifier(m_boostSystems[1], 1.0f, -1);
	GameEffectParticleSystem::SetSpawnModifier(m_boostSystems[0], intensity + 1.0f, -1);
	GameEffectParticleSystem::SetSpawnModifier(m_boostSystems[1], 1.0f, -1);
}

// Update: while the clock steps and the physics runs. An active effect on a plane racer with a
// particle system: the boost blend rises at twice the time step while boosting and falls at
// three times it otherwise (clamped to 0..1), but is then forced to zero: the boost systems are on at
// no intensity and the primary flame is at full intensity with the plane's throttle as its boost.
// The boost systems take the primary system's frame relative to the followed node. Otherwise the
// primary system is switched off.

int GameEffectAirEngine::Update(float dt)
{
	using namespace SlSimdMath;
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	if ((clock->m_stepMode != 0 && clock->m_stepRequested != 1) || SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running == 0)
	{
		return 0;
	}
	if (m_isActive)
	{
		GameEffectParticleSystem::Update(dt);
		Racer* const racer = m_pRacer;
		if (racer != 0 && m_pParticleInstance.Get() != 0 && racer->m_driveMode == ::eDriveMode_Plane)
		{
			SlAeroplane* const plane = static_cast<SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody);
			if (plane != 0)
			{
				float throttle;
				if (racer->IsBoosting() != 0)
				{
					m_boostBlend += dt + dt;
					m_boostBlend = m_boostBlend < 0.0f ? 0.0f : (m_boostBlend > 1.0f ? 1.0f : m_boostBlend);
					throttle = plane->m_controls.GetThrottle();
				}
				else
				{
					throttle = plane->m_controls.GetThrottle();
					m_boostBlend = m_boostBlend - dt * 3.0f;
					m_boostBlend = m_boostBlend < 0.0f ? 0.0f : (m_boostBlend > 1.0f ? 1.0f : m_boostBlend);
				}
				m_boostBlend = 0.0f;
				const float intensity = 1.0f - 0.0f;
				SetSystemActive(m_boostSystems[0].Get(), true);
				BoostEngineSetIntensity(m_boostBlend);
				PrimaryEngineSetIntensity(intensity, throttle);
				if (!m_isActive || m_pParticleInstance.Get() == 0 || m_pRelativeTo == 0)
				{
					return 0;
				}
				const SlMatrix4R world = SlMatrix4R::At(&m_pParticleInstance->m_world);
				const SlMatrix4& frame = world.AsMatrix4();
				const SlVec x = Normalise3(SlVec(frame.row[0]));
				const SlVec y = Normalise3(SlVec(frame.row[1]));
				const SlVec z = Cross3(x, y);
				const SlMatN inverse = InverseN(SlMatN(x, Cross3(z, x), z, SlVec(frame.row[3])));
				const SlMatrix4& other = m_pRelativeTo->m_world;
				SlMatrix4A local;
				MultiplyN(other, inverse).Store(local.Floats());
				SetLocalMatrix(m_boostSystems[0].Get(), 0xFFFFFFFF, local.AsMatrix4());
				SetLocalMatrix(m_boostSystems[1].Get(), 0xFFFFFFFF, local.AsMatrix4());
				return 0;
			}
		}
	}
	if (m_pParticleInstance.Get() != 0)
	{
		SetSystemActive(m_pParticleInstance.Get(), false);
	}
	return 0;
}

// Attach: the particle system's node goes to the engine node.
void GameEffectAirEngine::Attach(SeInstanceTransformNode* parent, SeInstanceTransformNode* engine, SlSimdMath::SlVector4*)
{
	AttachNode(m_pParticleInstance.Get(), parent, engine);
}

void GameEffectAirEngine::Start(float)
{
	GameEffectParticleSystem::Start(0.0f);
	GameEffectParticleSystem::SetSystemActive(GetSystem()->Get(), true);
	for (int i = 0; i < 2; ++i)
	{
		if (m_boostSystems[i] != 0)
		{
			GameEffectParticleSystem::SetSystemActive(m_boostSystems[i], true);
		}
	}
}

void GameEffectAirEngine::Stop()
{
	GameEffectParticleSystem::Stop();
	for (int i = 0; i < 2; ++i)
	{
		if (m_boostSystems[i] != 0)
		{
			GameEffectParticleSystem::SetSystemActive(m_boostSystems[i], false);
		}
	}
}

GameEffectAirEngine::GameEffectAirEngine()
{
	m_boostBlend = 0.0f;
	m_kind = kKind_AirEngine;
	m_isActive = false;
}

// The engine's three systems come from the three named definitions, all of them or none.
void GameEffectAirEngine::OnInstance2(SeInstanceNode* parent, char* primaryName, char* boostName, char* secondBoostName, unsigned int)
{
	const SePtr<SeNodeBase> primaryNode(SeApp::ms_pSingleton->FindNodeByName(primaryName, 1, 1).Get());
	const SePtr<SeNodeBase> boostNode(SeApp::ms_pSingleton->FindNodeByName(boostName, 1, 1).Get());
	const SePtr<SeNodeBase> secondBoostNode(SeApp::ms_pSingleton->FindNodeByName(secondBoostName, 1, 1).Get());
	m_boostSystems[0] = m_boostSystems[1] = m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
	if (parent == 0 || primaryNode.Get() == 0 || boostNode.Get() == 0 || secondBoostNode.Get() == 0)
	{
		return;
	}
	m_pParticleInstance = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionNode*>(primaryNode.Get())->Instance(0, parent, 1).Get()));
	m_boostSystems[0] = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionNode*>(boostNode.Get())->Instance(0, parent, 1).Get()));
	m_boostSystems[1] = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(static_cast<SeDefinitionNode*>(secondBoostNode.Get())->Instance(0, parent, 1).Get()));
}

// The boost systems and the engine's own system are switched off, taken out of the graph and let go.
void GameEffectAirEngine::Destroy()
{
	for (int i = 0; i < 2; ++i)
	{
		if (m_boostSystems[i].Get() != 0)
		{
			GameEffectParticleSystem::SetSystemActive(m_boostSystems[i], false);
			m_boostSystems[i]->RemoveFromGraph(1);
		}
		m_boostSystems[i] = 0;
	}
	if (m_pParticleInstance.Get() != 0)
	{
		GameEffectParticleSystem::SetSystemActive(m_pParticleInstance, false);
		m_pParticleInstance->RemoveFromGraph(1);
	}
	m_pParticleInstance = 0;
}

GameEffectAirEngine::~GameEffectAirEngine()
{
	Destroy();
}

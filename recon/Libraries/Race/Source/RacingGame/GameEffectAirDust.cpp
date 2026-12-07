#include "GameEffectAirDust.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "Libraries/Race/Source/GameEffect.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kForwardEase = 16.0f;

	// a row of the particle node's local matrix, the node marked changed (dirty bit, flag 4) first: a function of the
	// original's (name guessed): UpdateMatrix re-reads the node and marks it once per row
	// kept: an inline of the original (see above)
	inline SlSimdMath::SlVector4& LocalRow(GameEffectAirDust* effect, unsigned int row)
	{
		SeInstanceParticleSystemNode* const node = effect->m_pParticleInstance;
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		return node->m_local.row[row];
	}
}

GameEffectAirDust::GameEffectAirDust()
{
	m_isActive = false;
	m_unknownF0 = 0;
	m_kind = kKind_AirDust;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_lastForward);
}

void GameEffectAirDust::UpdateMatrix()
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->GetPhysicsBody() == 0)
	{
		return;
	}
	if (m_pParticleInstance == 0 || racer->m_driveMode != ::eDriveMode_Plane)
	{
		return;
	}
	SlVector4& side = LocalRow(this, 0);
	SlVector4& up = LocalRow(this, 1);
	SlVector4& forward = LocalRow(this, 2);
	SlVector4& position = LocalRow(this, 3);
	SlVec(g_SlVector4_YAxis).Store(up);
	forward = racer->GetPhysicsBody()->m_shapeTransform.row[2];
	const SlVec eased = SlSimdMath::SlVec(GameEffect::LerpVec3(m_lastForward, forward, kForwardEase));
	eased.Store(forward);
	const SlVec direction = Normalise3(eased);
	direction.Store(forward);
	Cross3(direction, SlVec(up)).Store(side);
	const SlVec at(racer->GetPhysPosition());
	at.Store(position);
	(SlVec::Splat(GameDatabase::m_pRacerParams->m_effects.m_airDustOffsetZ) * forward + at).Store(position);
	m_lastForward = forward;
}

// stops the dust and lets go of its particle node
void GameEffectAirDust::Destroy()
{
	SePtr<SeInstanceParticleSystemNode >& node = m_pParticleInstance;
	if (node.Get() != 0)
	{
		node->RemoveFromGraph(1);
	}
	node = static_cast<SeInstanceParticleSystemNode*>(0);
}

int GameEffectAirDust::Update(float deltaTime)
{
	SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	if (clock->m_stepMode == 0 || clock->m_stepRequested == 1)
	{
		const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
		if (physics->m_running != 0 && m_isActive != 0)
		{
			GameEffectParticleSystem::Update(deltaTime);

			Racer* const racer = m_pRacer;
			if (racer != 0 && m_pParticleInstance.Get() != 0 &&
				racer->m_driveMode == ::eDriveMode_Plane && racer->m_models[::eVehicleType_Plane].m_pBody != 0)
			{
				UpdateMatrix();
			}
		}
	}
	return 0;
}

GameEffectAirDust::~GameEffectAirDust()
{
	Destroy();
}

void GameEffectAirDust::Start(float)
{
	GameEffectParticleSystem::Start(0.0f);
}

// 0x00885AD0: forwards to GameEffectParticleSystem::Stop (0x006EF500)
void GameEffectAirDust::Stop()
{
	this->::GameEffectParticleSystem::Stop();
}

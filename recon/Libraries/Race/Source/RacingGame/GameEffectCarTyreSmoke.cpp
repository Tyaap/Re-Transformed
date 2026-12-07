// One particle system with one emitter node per wheel. A wheel's current surface slot (1-based,
// 0 = none, -1 = not started) is kept in m_wheelSlots.
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "GameEffectCarTyreSmoke.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/CarSkidMarks.h"
#include "Libraries/Race/Source/RacingGame/SurfaceType.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void GameEffectCarTyreSmoke::Start(float)
{
	GameEffect::Start(0.0f);
	SeInstanceParticleSystemNode* const system = m_system.Get();
	if (system != 0)
	{
		for (unsigned int wheel = 0; wheel < m_wheelCount; ++wheel)
		{
			m_wheelNodes[wheel]->m_pEmitter->m_bOn = 0;
			m_wheelSlots[wheel] = -1;
		}
		GameEffectParticleSystem::SetSystemActive(system, true);
	}
}

void GameEffectCarTyreSmoke::Stop()
{
	GameEffect::Stop();
	SeInstanceParticleSystemNode* const system = m_system.Get();
	if (system != 0)
	{
		for (unsigned int wheel = 0; wheel < m_wheelCount; ++wheel)
		{
			m_wheelNodes[wheel]->m_pEmitter->m_bOn = 0;
			m_wheelSlots[wheel] = -1;
		}
		GameEffectParticleSystem::SetSystemActive(system, false);
	}
}

// wheel: which emitter; surface: the wheel's surface type; (the third argument, the wheel's
// surface id, is not read)
void GameEffectCarTyreSmoke::SetSurfaceParams(unsigned int wheel, unsigned int surface, unsigned int, const CarWheel& carWheel,
	const SlSimdMath::SlVector4& position)
{
	if (wheel >= 8)
	{
		return;
	}
	const int previousSlot = m_wheelSlots[wheel];
	int slot = 0;
	if (previousSlot >= 1 && m_surfaces[previousSlot - 1].m_hash == surface)
	{
		slot = previousSlot;
	}
	else
	{
		const unsigned int count = m_surfaceCount;
		for (unsigned int i = 0; i < count && slot == 0; ++i)
		{
			if (m_surfaces[i].m_hash == surface)
			{
				slot = i + 1;
			}
		}
	}

	SlInstanceParticleEmitter* const emitter = m_wheelNodes[wheel]->m_pEmitter;
	if (_mm_movemask_ps(_mm_cmpeq_ps(SlSimdMath::SlVec(position).m, SlSimdMath::SlVec(g_SlVector4_Zero).m)) == 0xF)
	{
		// (an empty function is called here)
		emitter->m_bOn = 0;
	}
	else if (slot < 1)
	{
		if (previousSlot != slot)
		{
			emitter->m_bOn = 0;
		}
	}
	else
	{
		if (previousSlot > 0)
		{
			emitter->m_bOn = 1;
		}
		if (previousSlot != slot)
		{
			emitter->m_fOffsetU = m_surfaces[slot - 1].m_offsetU;
			emitter->m_fOffsetV = m_surfaces[slot - 1].m_offsetV;
		}

		const float wheelSpeed = carWheel.m_contactSpeed;
		unsigned int smokes = surface;
		if ((g_CarTyreMarksPool_Usage & (1u << (surface & 0x1F))) != 0)
		{
			smokes = 1;
		}
		const float slipA = carWheel.m_slideSkid;
		const float slipB = carWheel.m_spinSkid;
		const float slipC = carWheel.m_slideGrip;
		const float maxBC = slipC <= slipB ? slipB : slipC;
		const float maxAC = slipC <= slipA ? slipA : slipC;
		float slip = maxBC <= maxAC ? maxAC : maxBC;
		Racer* const racer = m_pRacer;
		if (racer != 0 && racer->IsDrifting() != 0 && slip < 0.5f)
		{
			slip = 0.5f;
		}

		// the velocity modifier's ranges (type 0)
		const float speedMin = m_speedRange[0][0];
		const float speedRatio = (wheelSpeed - speedMin) / (m_speedRange[0][1] - speedMin);
		const float speedFraction = speedRatio >= 0.0f ? (speedRatio > 1.0f ? 1.0f : speedRatio) : 0.0f;
		float speed = 1.0f;
		float scale;
		if (surface == SurfaceType_Cobbles || surface == SurfaceType_Concrete || surface == SurfaceType_Tarmac || surface == SurfaceType_Default)
		{
			speed = speedFraction + 1.0f;
			scale = slip;
		}
		else
		{
			scale = (m_valueRange[0][1] - m_valueRange[0][0]) * speedFraction + slip * 0.5f;
		}

		if (previousSlot < 1)
		{
			emitter->m_previousWorld.row[3] = position;
		}
		emitter->m_world.row[3] = position;
		// the wheel node moved to the smoke position (rotation kept)
		SeInstanceTransformNode* const node = m_wheelNodes[wheel].Get();
		const SeGraphNode* const parent = node->GetParent().Get();
		if (parent != 0)
		{
			const SlSimdMath::SlMat inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(static_cast<const SeInstanceTransformNode*>(parent)->m_world));
			const SlSimdMath::SlMatrix4& world = node->m_world;
			const SlSimdMath::SlVec l0 = SlSimdMath::Transform(SlSimdMath::SlVec(world.row[0]), inverse);
			const SlSimdMath::SlVec l1 = SlSimdMath::Transform(SlSimdMath::SlVec(world.row[1]), inverse);
			const SlSimdMath::SlVec l2 = SlSimdMath::Transform(SlSimdMath::SlVec(world.row[2]), inverse);
			const SlSimdMath::SlVec l3 = SlSimdMath::Transform(SlSimdMath::SlVec(position), inverse);
			SlSimdMath::SlMatrix4& local = node->m_local;
			l0.Store(local.row[0]);
			l1.Store(local.row[1]);
			l2.Store(local.row[2]);
			l3.Store(local.row[3]);
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
			}
		}

		float intensity = 0.0f;
		if (smokes != 0 && scale > 0.001f)
		{
			SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_load_ss(&scale))).Store(emitter->m_scaleMul);
			SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_load_ss(&speed))).Store(emitter->m_velocityMul);
			intensity = scale;
		}
		emitter->m_fSpawnRateModifier = intensity;
	}
	m_wheelSlots[wheel] = slot;
}

void GameEffectCarTyreSmoke::OnPostUpdate()
{
	if (m_isActive == 0 || m_wheelCount == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_driveMode != ::eDriveMode_Car)
	{
		return;
	}
	const CarPhysics* const car = static_cast<const CarPhysics*>(racer->m_models[::eVehicleType_Car].m_pBody);
	if (car == 0)
	{
		return;
	}
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		const CarWheel* const carWheel = car->m_pWheels[wheel];
		const unsigned int surfaceType = carWheel->m_surfaceType;
		const unsigned int surfaceId = carWheel->m_surface;
		SetSurfaceParams(wheel, surfaceType, surfaceId, *carWheel, racer->GetVehicleModel(::eVehicleType_Car)->m_wheels[wheel].m_skidPoint);
	}
}

void GameEffectCarTyreSmoke::Destroy()
{
	if (m_system.Get() != 0)
	{
		GameEffectParticleSystem::SetSystemActive(m_system.Get(), false);
		m_system->RemoveFromGraph(1);
	}
	m_system = static_cast<SeInstanceParticleSystemNode*>(0);
	for (unsigned int wheel = 0; wheel < m_wheelCount; ++wheel)
	{
		m_wheelNodes[wheel] = 0;
	}
	m_wheelCount = 0;
}

GameEffectCarTyreSmoke::GameEffectCarTyreSmoke()
{
	m_kind = kKind_CarTyreSmoke;
	m_isActive = false;
	m_surfaceCount = 0;
	m_wheelCount = 0;
	m_system = static_cast<SeInstanceParticleSystemNode*>(0);
	for (int wheel = 0; wheel < 8; ++wheel)
	{
		m_wheelSlots[wheel] = -1;
		m_wheelNodes[wheel] = 0;
	}
}

GameEffectCarTyreSmoke::~GameEffectCarTyreSmoke()
{
	Destroy();
}

// The system and one emitter node per wheel, with their emission off; the system goes under the
// parent if there is one.
void GameEffectCarTyreSmoke::InstanceSystem(SeInstanceNode* parent, const char* systemName, const char* emitterName, unsigned int count)
{
	const SePtr<SeDefinitionNode> system = SeApp::ms_pSingleton->FindNodeByName(systemName, 1, 1);
	const SePtr<SeDefinitionNode> emitter = SeApp::ms_pSingleton->FindNodeByName(emitterName, 1, 1);
	if (system.Get() != 0 && emitter.Get() != 0)
	{
		system->OnReset();
		m_system = SePtr<SeInstanceParticleSystemNode>(system->Instance(0, 0, 0));
		m_system->OnReset();
		for (unsigned int i = 0; i < count; ++i)
		{
			m_wheelNodes[i] = SePtr<SeInstanceParticleEmitterNode>(emitter->Instance(0, m_system.Get(), 1));
			m_wheelNodes[i]->m_pEmitter->m_bOn = 0;
		}
		if (parent != 0)
		{
			parent->AddChildHead(SePtr<SeGraphNode>(m_system.Get()));
		}
		m_wheelCount = count;
	}
}

int GameEffectCarTyreSmoke::Update(float)
{
	return 0;
}

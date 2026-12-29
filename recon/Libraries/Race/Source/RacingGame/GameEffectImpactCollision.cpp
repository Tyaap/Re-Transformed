#include "GameEffectImpactCollision.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtrBase.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "RacerCollisionListener.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <math.h>

float g_ImpactCollision_NormalOffset = -0.1f;  // 0x00BA6F8C  -0.1
float g_ImpactCollision_MaxAngle = 80.0f;  // 0x00BA704C  80 (degrees)

void GameEffectImpactCollision::Init()
{
	m_impactTimer = 0.0f;
	m_impactPosition = g_SlVector4_Zero;
}

GameEffectImpactCollision::GameEffectImpactCollision()
{
	m_impactTimer = 0.0f;
	m_kind = kKind_ImpactCollision;
	m_impactPosition = g_SlVector4_Zero;
}

void GameEffectImpactCollision::OnInstance2(SeInstanceNode* parent, char* name, unsigned int)
{
	const SePtr<SeNodeBase> definition(SeApp::ms_pSingleton->FindNodeByName(name, 1, 1).Get());
	// the named node is a particle system definition
	SeDefinitionNode* const node = static_cast<SeDefinitionNode*>(definition.Get());
	if (node == 0)
	{
		return;
	}
	m_pParticleInstance = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(node->Instance(0, parent, 1).Get()));
	SeInstanceParticleSystemNode* const particles = m_pParticleInstance.Get();
	particles->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
}

// the re-trigger timer runs down. While running (as the surface effect: active,
// a racer and a particle system, the clock not frame stepping, physics running and the racer not
// hidden) the particles update, and a fresh vehicle hit (listener) on the racer's
// kind of surface (4 on land, 8 on water; not 0x10200) whose normal meets the hitting body's
// velocity within the tweaked angle (degrees) re-triggers an idle effect: 0.2 s
// timer, the contact point (its x and z zeroed, pushed along the normal) kept in
// the body's frame, the particles placed on a frame built from the normal and the body's up axis
// flattened against it. The particles then follow the kept point on the racer's body unless the
// definition places them in world space (flag 1).
int GameEffectImpactCollision::Update(float deltaTime)
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	int running;
	if (!m_isActive || racer == 0 || m_pParticleInstance.Get() == 0 ||
		(SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode != 0 && SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested != 1) ||
		(SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running == 0 && SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_singleStepDone == 0) ||
		(racer->m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		running = 0;
	}
	else
	{
		running = 1;
	}
	if (m_impactTimer > 0.0f)
	{
		m_impactTimer = m_impactTimer - deltaTime;
	}
	if (running != 0)
	{
		GameEffectParticleSystem::Update(deltaTime);
		const RacerCollisionListener* const listener =
			racer->GetVehicleModel(static_cast<eVehicleTypes>(racer->GetVehicleModelType()))->m_pListener;
		if (listener != 0 && listener->m_vehicleHit != RacerCollisionListener::kHit_None && listener->m_shuntSeverity != 0)
		{
			unsigned int material = 4;
			if (racer->m_driveMode == eDriveMode_Plane)
			{
				material = 8;
			}
			const SlCollisionPoint& point = listener->m_lastPoint;
			if ((point.m_material[0] & (CollisionMaterial_NoEffects | CollisionMaterial_PlaneAvoid)) == 0 && (material & point.m_material[0]) != 0)
			{
				SlCollisionObject* const own = point.m_pObjectA == racer->GetPhysicsBody() ? point.m_pObjectA : point.m_pObjectB;
				const SlBody* const body = own->GetAsPhysicsBody();
				SlVector4 normal = point.m_normal;
				if (point.m_pObjectA == racer->GetPhysicsBody())
				{
					normal = SlVec(normal) * SlVec(g_SlVector4_NegativeOne);
				}
				const SlVec heading = Normalise3(SlVec(body->m_velocity.m_linear));
				float cosine;
				if (Dot3(heading, SlVec(normal)).X() < -1.0f)
				{
					cosine = -1.0f;
				}
				else if (Dot3(heading, SlVec(normal)).X() > 1.0f)
				{
					cosine = 1.0f;
				}
				else
				{
					cosine = Dot3(heading, SlVec(normal)).X();
				}
				const float angle = acosf(cosine);
				if (angle < g_ImpactCollision_MaxAngle * static_cast<double>(kDegreesToRadians) && !GetSystemHasParticles(m_pParticleInstance.Get()) &&
					m_impactTimer <= 0.0f)
				{
					SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
					node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
					m_pParticleInstance->OnTrigger();
					m_impactTimer = 0.2f;
					const SlMatrix4& frame = body->m_shapeTransform;
					const SlVec up = SlVec(frame.row[1]);
					const SlVec flat = up - Dot3Splat(up, SlVec(normal)) * SlVec(normal);
					const SlVec tangent = Normalise3(flat);
					SlVector4 local = body == point.m_pObjectA ? point.m_localA : point.m_localB;
					local.Y() = 0.0f;
					local.X() = 0.0f;
					const SlVec p = SlVec(local);
					const SlVec world = SplatX(p) * SlVec(frame.row[0]) + SplatY(p) * SlVec(frame.row[1]) +
						(SplatZ(p) * SlVec(frame.row[2]) + SlVec(frame.row[3])) + g_ImpactCollision_NormalOffset * SlVec(normal);
					InverseTransformPoint(world, frame).Store(m_impactPosition);
					SlMatrix4 transform;
					Normalise3(Cross3(tangent, SlVec(normal))).Store(transform.row[0]);
					tangent.Store(transform.row[1]);
					transform.row[2] = normal;
					SetW(world, SlVec(cOne)).Store(transform.row[3]);
					// uncapped (not in the original game): a new burst, the last one's particles gone: drawn at its point
					// at once, not slid there from the last one's
					SeWindowManager_SnapTree(node);
					SetParticleSystemWorldTransform(transform, 1);
				}
			}
		}
	}
	SeInstanceParticleSystemNode* const node = m_pParticleInstance;
	if (node != 0)
	{
		const SeDefinitionParticleSystemNode* const definition =
			node->GetDefinitionPtr<const SeDefinitionParticleSystemNode*>();
		if ((definition->m_flags & SeDefinitionParticleSystemNode::kSystemFlag_WorldSpace) == 0)
		{
			const SlVector4 position = TransformPoint(SlVec(m_impactPosition), racer->GetPhysicsBody()->m_shapeTransform);
			SetParticleSystemWorldTransform(position, 1);
		}
	}
	return 0;
}

// 0x00885210 folded on PC with GameEffectAirDust::Start
void GameEffectImpactCollision::Start(float)
{
	GameEffectParticleSystem::Start(0.0f);
}

// 0x00885AD0 folded on PC with GameEffectAirDust::Stop
void GameEffectImpactCollision::Stop()
{
	GameEffectParticleSystem::Stop();
}

GameEffectImpactCollision::~GameEffectImpactCollision()
{
	if (m_pParticleInstance != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
		SeInstanceParticleSystemNode* const node = m_pParticleInstance;
		node->RemoveFromGraph(1);
	}
	m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
}

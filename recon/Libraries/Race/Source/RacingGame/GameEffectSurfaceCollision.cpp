#include "GameEffectSurfaceCollision.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "RacerCollisionListener.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

float g_SurfaceCollision_NormalOffset = -0.1f;  // 0x00BA71BC  -0.1
float g_SurfaceCollision_MoveThreshold = 0.1f;  // 0x00BA727C  0.1
float g_SurfaceCollision_VelocityMax = 1.0f;  // 0x00BA72E8  1
float g_SurfaceCollision_VelocityMin = 0.5f;  // 0x00BA72EC  0.5
float g_SurfaceCollision_SpawnMax = 1.0f;  // 0x00BA72F0  1
float g_SurfaceCollision_SpawnMin = 0.5f;  // 0x00BA72F4  0.5
float g_SurfaceCollision_ScaleMax = 1.0f;  // 0x00BA72F8  1
float g_SurfaceCollision_ScaleMin = 0.25f;  // 0x00BA72FC  0.25
float g_SurfaceCollision_SpeedMax = 40.0f;  // 0x00BA7300  40
float g_SurfaceCollision_SpeedMin = 5.0f;  // 0x00BA7304  5

void GameEffectSurfaceCollision::Init()
{
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(&m_contactPosition.X());
}

// no contact yet
GameEffectSurfaceCollision::GameEffectSurfaceCollision()
{
	m_kind = kKind_SurfaceCollision;
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(&m_contactPosition.X());
}

// Update (while the effect is on, has a racer and a particle system, the clock is not paused and
// physics runs, and the racer is not under the all-star status): the particles update; then, when the
// racer's vehicle listener has a hit and the racer moves faster than the minimum speed, a contact
// of the vehicle type's surface material (8 for a plane, else 4; not 0x10200) with contact time
// left places the effect. The point (its local point on the racer's body, flattened to y 0 and
// moved a little out along the normal pointing away from what was hit) is kept in body space
// unless the particles are still alive and it moved less than the threshold; spawn,
// velocity and scale go from their minimum to 1 with the sliding speed (the speed less its part
// along the normal) between the minimum and maximum speed, at the point in the world. The
// particles always follow the kept point on the body (unless their definition says otherwise)
// and stop spawning when nothing placed them.
int GameEffectSurfaceCollision::Update(float deltaTime)
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	const bool running = m_isActive && racer != 0 && m_pParticleInstance.Get() != 0 &&
		(clock->m_stepMode == 0 || clock->m_stepRequested == 1) &&
		(physics->m_running != 0 || physics->m_singleStepDone != 0) &&
		(racer->m_statusController.m_activeStatusMask & status_AllStar) == 0;
	int placed = 0;
	if (running)
	{
		GameEffectParticleSystem::Update(deltaTime);
		const RacerCollisionListener* const listener =
			racer->GetVehicleModel(static_cast<eVehicleTypes>(racer->GetVehicleModelType()))->m_pListener;
		if (listener != 0 && listener->m_vehicleHit != RacerCollisionListener::kHit_None &&
			LengthSq3(SlVec(racer->GetPhysicsBody()->m_velocity.m_linear)).X() > g_SurfaceCollision_SpeedMin * g_SurfaceCollision_SpeedMin)
		{
			unsigned int material = 4;
			if (racer->m_driveMode == eDriveMode_Plane)
			{
				material = 8;
			}
			const SlCollisionPoint& point = listener->m_lastPoint;
			if ((material & point.m_material[0]) != 0 && (point.m_material[0] & (CollisionMaterial_NoEffects | CollisionMaterial_PlaneAvoid)) == 0 && listener->m_contactTime > 0.0f)
			{
				// the normal, pointing away from what was hit
				SlVector4 normal = point.m_normal;
				if (point.m_pObjectA == racer->GetPhysicsBody())
				{
					normal = SlVec(normal) * SlVec(g_SlVector4_NegativeOne);
				}
				SlCollisionObject* const own = point.m_pObjectA == racer->GetPhysicsBody() ? point.m_pObjectA : point.m_pObjectB;
				const SlBody* const body = own->GetAsPhysicsBody();
				SlVector4 local = body == point.m_pObjectA ? point.m_localA : point.m_localB;
				local.Y() = 0.0f;
				const SlMatrix4& frame = body->m_shapeTransform;
				const SlVec p = SlVec(local);
				const SlVec world = SplatX(p) * SlVec(frame.row[0]) + SplatY(p) * SlVec(frame.row[1]) +
					(SplatZ(p) * SlVec(frame.row[2]) + SlVec(frame.row[3])) + g_SurfaceCollision_NormalOffset * SlVec(normal);
				const SlVector4 contact = InverseTransformPoint(world, frame);
				const SlVector4 worldPoint = world;
				const int near = LengthSq3(SlVec(contact) - SlVec(m_contactPosition)).X() <
					g_SurfaceCollision_MoveThreshold * g_SurfaceCollision_MoveThreshold;
				const int alive = GetSystemHasParticles(m_pParticleInstance.Get());
				if (near != 0 || alive == 0)
				{
					if (alive == 0)
					{
						if (near == 0)
						{
							// uncapped (not in the original game): the last sparks are gone and these are at another
							// point of the car: drawn there at once, not slid across to it
							SeWindowManager_SnapTree(m_pParticleInstance.Get());
						}
						m_contactPosition = contact;
					}
					const SlVector4 along = Dot3(SlVec(racer->GetPhysicsBody()->m_velocity.m_linear), SlVec(normal));
					const SlVec slide = SlVec(racer->GetPhysicsBody()->m_velocity.m_linear) - SplatX(SlVec(along)) * SlVec(normal);
					const float ratio = SlUnitRatio(Sqrt(LengthSq3(slide)).X(), g_SurfaceCollision_SpeedMin, g_SurfaceCollision_SpeedMax);
					const float velocity = g_SurfaceCollision_VelocityMax * ratio + g_SurfaceCollision_VelocityMin * (1.0f - ratio);
					const float scale = g_SurfaceCollision_ScaleMax * ratio + g_SurfaceCollision_ScaleMin * (1.0f - ratio);
					const float spawn = g_SurfaceCollision_SpawnMax * ratio + (1.0f - ratio) * g_SurfaceCollision_SpawnMin;
					SlMatrix4 transform;
					SlVec(cXAxis).Store(transform.row[0]);
					SlVec(cYAxis).Store(transform.row[1]);
					SlVec(cZAxis).Store(transform.row[2]);
					SetW(SlVec(worldPoint), SlVec(cOne)).Store(transform.row[3]);
					SetSpawnModifier(m_pParticleInstance, spawn, -1);
					SetVelModifier(m_pParticleInstance, velocity, -1);
					SetScaleModifier(m_pParticleInstance, scale, -1);
					SetParticleSystemWorldTransform(transform, 1);
					placed = 1;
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
			const SlVector4 position = TransformPoint(SlVec(m_contactPosition), racer->GetPhysicsBody()->m_shapeTransform);
			SetParticleSystemWorldTransform(position, 1);
		}
	}
	if (placed == 0)
	{
		SetSpawnModifier(m_pParticleInstance, 0.0f, -1);
	}
	return 0;
}

// 0x00885AD0 folded on PC with GameEffectAirDust::Stop
void GameEffectSurfaceCollision::Stop()
{
	GameEffectParticleSystem::Stop();
}

// the particles start at once (no delay) with no spawn modifier on the system.
void GameEffectSurfaceCollision::Start(float)
{
	GameEffectParticleSystem::Start(0.0f);
	GameEffectParticleSystem::SetSpawnModifier(m_pParticleInstance, 0.0f, -1);
}

// Instancing the surface effect: the particle definition of the given name (definitions and
// instances) is reset (OnReset) and instanced on its own (Instance) as the
// effect's particle system, which is reset too; with a parent it goes under the parent
// (AddChildHead) when it has no parent yet, and its particles start
// again.

void GameEffectSurfaceCollision::OnInstance2(SeInstanceNode* parent, char* name, unsigned int)
{
	const SePtr<SeNodeBase> definition(SeApp::ms_pSingleton->FindNodeByName(name, 1, 1).Get());
	// the named node is a particle system definition
	SeDefinitionNode* const node = static_cast<SeDefinitionNode*>(definition.Get());
	if (node == 0)
	{
		return;
	}
	node->OnReset();
	m_pParticleInstance = SePtr<SeInstanceParticleSystemNode>(static_cast<SeInstanceParticleSystemNode*>(node->Instance(0, 0, 1).Get()));
	m_pParticleInstance->OnReset();
	if (parent != 0 && m_pParticleInstance->GetParent().Get() == 0)
	{
		parent->AddChildHead(SePtr<SeGraphNode>(m_pParticleInstance.Get()));
	}
	if (m_pParticleInstance->m_pSystem != 0)
	{
		m_pParticleInstance->m_pSystem->ResetParticles();
	}
}

// The surface collision effect switches off its particle system, takes it out of the
// graph (RemoveFromGraph(1)) and lets it go; the particle effect base's destructor runs
// after it.
GameEffectSurfaceCollision::~GameEffectSurfaceCollision()
{
	SeInstanceParticleSystemNode* const node = m_pParticleInstance.Get();
	if (node != 0)
	{
		SetSystemActive(node, false);
		m_pParticleInstance->RemoveFromGraph(1);
	}
	m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
}

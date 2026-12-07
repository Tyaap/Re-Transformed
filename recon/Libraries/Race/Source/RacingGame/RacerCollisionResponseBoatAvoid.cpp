// The boat's avoidance, built like the plane's: a look-ahead ray ("BoatAvoidRay") and a sphere phantom ("BoatAvoidPhantom") in
// the physics manager's collision world. Above a crawl (6.7 along its heading) the boat looks ahead its look-ahead time; the
// ray's first hit steers it away (towards the side the surface faces), harder the more glancingly it meets the surface on the
// level, and its steering input eases towards that. The phantom pushes the boat off what it touches (OnAddPoint: the racer
// parameters for near, range, push and damping).
// The racer, the boat body's own members and the racer parameters are still read by offset.
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "RacerCollisionResponseBoatAvoid.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "RacerParamsClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <new>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_RacerCollisionResponseBoatAvoid_Mask = 0x80000u;                 // 0x00BB4FAC
float g_BoatAvoid_RayStep = 20.0f;                                           // 0x00BB506C (20)
float g_BoatAvoid_Cooldown = 0.05f;                                          // 0x00BB50D8 (0.05)

namespace
{
	const double kMinimumSpeed = 6.706136f;
}

void RacerCollisionResponseBoatAvoid::Reset()
{
	m_cooldown = 0.0f;
	m_avoidSteer = 0.0f;
	m_steerInput = 0.0f;
}

// out of the collision world, then the phantom and the ray go with their members
RacerCollisionResponseBoatAvoid::~RacerCollisionResponseBoatAvoid()
{
	m_pBody = 0;
	m_pSphere = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_phantom);
}

void RacerCollisionResponseBoatAvoid::Update(float dt, BoatPhysics* boat)
{
	SlBody* const body = boat;
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
	if (racer == 0)
	{
		return;
	}
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}
	racer->m_stickSensitivityX = 0.0f;
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	if (params->m_collision.m_boatAvoid.m_enable != 0)
	{
		m_pBody = body;
		if ((RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer) & g_RacerCollisionResponseBoatAvoid_Mask) != 0)
		{
			const float left = m_cooldown - dt;
			m_cooldown = left;
			if (left < 0.0f)
			{
				m_cooldown = 0.0f;
				m_avoidSteer = 0.0f;
			}
			using SlSimdMath::SlVec;
			const SlSimdMath::SlMatrix4& transform = body->m_shapeTransform;
			const SlVec heading(transform.row[2]);
			const float speed = SlSimdMath::Dot3(SlVec(body->m_velocity.m_linear), heading).X();
			if (speed <= kMinimumSpeed)
			{
				racer->m_stickSensitivityX = 0.0f;
				return;
			}
			SlSimdMath::SlVector4 ray;
			(heading * (speed * params->m_collision.m_boatAvoid.m_lookaheadTimeToAvoid)).Store(ray);
			float steerTarget = 0.0f;
			if (m_ray.RayCast(transform.row[3], ray, CollisionTypes_World, body, 0, g_BoatAvoid_RayStep, g_RacerCollisionResponseBoatAvoid_Mask) != 0)
			{
				const SlVec normal(m_ray.m_pResults[0].m_normal);
				m_avoidSteer = SlSimdMath::Dot3(SlVec(transform.row[0]), normal).X() < 0.0f ? -1.0f : 1.0f;
				// how squarely the heading meets the surface, both flattened onto the level
				const SlVec up(g_SlVector4_YAxis);
				const SlVec forwardAxis(transform.row[2]);
				const SlVec forward = SlSimdMath::Normalise3(forwardAxis - SlSimdMath::Dot3Splat(forwardAxis, up) * up);
				const SlVec across = normal - SlSimdMath::Dot3Splat(up, normal) * up;
				const SlVec product = across * forward;
				// (the clamp evaluates its argument at each use)
				const float clamped = fabsf(SlSimdMath::Sum3(product).X()) < 0.0f ? 0.0f : (fabsf(SlSimdMath::Sum3(product).X()) > 1.0f ? 1.0f : fabsf(SlSimdMath::Sum3(product).X()));
				const float radians = asinf(clamped);
				const float degrees = static_cast<float>(radians * static_cast<double>(kRadiansToDegrees));
				const float quarter = degrees / 90.0f;
				const float square = 1.0f - quarter;
				const float strength = (1.0f - powf(square, params->m_collision.m_boatAvoid.m_steerPowerForAngle)) * params->m_collision.m_boatAvoid.m_maxSteerAmount;
				steerTarget = strength * m_avoidSteer;
				m_cooldown = g_BoatAvoid_Cooldown;
			}
			m_pSphere->m_radius = params->m_collision.m_boatAvoid.m_maxSphereSize;
			m_phantom.SetWorldTransform(m_pBody->m_shapeTransform);
			m_phantom.InternalCheckPairs(1);
			SlMoveTowards(&m_steerInput, steerTarget, fabsf(steerTarget - m_steerInput) * params->m_collision.m_boatAvoid.m_steerAccelRate * dt);
			racer->m_stickSensitivityX = m_steerInput;
			m_pBody = 0;
			return;
		}
	}
	m_cooldown = 0.0f;
	m_avoidSteer = 0.0f;
	m_steerInput = 0.0f;
}

void RacerCollisionResponseBoatAvoid::OnAddPoint(SlCollisionPoint* point)
{
	if ((point->m_material[0] & g_RacerCollisionResponseBoatAvoid_Mask) == 0)
	{
		return;
	}
	// the point's normal (flipped when the body is the point's second object) pushes the body away by
	// its mass times the push faded out over the avoidance range, plus a damping of its speed into the normal
	using namespace SlSimdMath;
	SlBody* const body = m_pBody;
	SlVector4 normal = SlVec(point->m_normal);
	if (body == point->m_pObjectB)
	{
		normal = SlVec(-1.0f, -1.0f, -1.0f, -1.0f) * SlVec(normal);
	}
	const RacerParamsCollision::AvoidParams& params = GameDatabase::m_pRacerParams->m_collision.m_boatAvoid;
	const float ratio = SlUnitRatio(params.m_maxSphereSize - fabsf(point->m_depth), params.m_minSphereSize, params.m_maxSphereSize);
	const float fade = 1.0f - ratio;
	const float closing = Dot3(SlVec(body->m_velocity.m_linear), SlVec(normal)).X();
	float damping = 0.0f;
	if (closing < 0.0f)
	{
		damping = fade * -closing * params.m_velocityAccel;
	}
	const float scale = (fade * params.m_penetrationAccel + damping) * body->m_mass;
	const SlVector4 force = SlVec::Splat(scale) * SlVec(normal);
	body->AddWorldForce(force);
}

// The constructor: the look-ahead ray (5 results) and the sphere phantom around the boat, both
// colliding with collision type 2 against flags 0x10000 and in the physics manager's collision world.
RacerCollisionResponseBoatAvoid::RacerCollisionResponseBoatAvoid()
{
	m_ray.SetName("BoatAvoidRay");
	m_ray.SetCollisionType(CollisionTypes_AvoidRay);
	m_ray.SetCollisionFlags(CollisionTypes_World);
	m_ray.SetResultPointers(m_rayResults, 5);
	m_pSphere = new (0x10) SlCollShapeSphere();
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::BLUE.m_packed;
	m_phantom.SetName("BoatAvoidPhantom");
	m_phantom.SetShape(m_pSphere);
	m_phantom.SetCollisionListener(this);
	m_phantom.SetCollisionType(CollisionTypes_AvoidRay);
	m_phantom.SetCollisionFlags(CollisionTypes_World);
	m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_AvoidRay);
	m_phantom.m_pShape->m_collisionFlags = CollisionTypes_World;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
	m_cooldown = 0.0f;
	m_avoidSteer = 0.0f;
	m_steerInput = 0.0f;
}

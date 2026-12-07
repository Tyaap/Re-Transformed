#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectCollision.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include <new>
#include <string.h>
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// A solid body's point is where the weapon was hit; then each of the two objects is resolved against it.

void WeaponObjectCollision::OnAddPoint(SlCollisionPoint* point)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	const SlBody* const bodyA = point->m_pObjectA->GetAsPhysicsBody();
	const SlBody* const bodyB = point->m_pObjectB->GetAsPhysicsBody();
	if (bodyA != 0 && (bodyA->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		m_pWeapon->m_direction = point->m_worldA;
	}
	else if (bodyB != 0 && (bodyB->m_pShape->m_collisionType & CollisionTypes_Racer) != 0)
	{
		m_pWeapon->m_direction = point->m_worldB;
	}
	m_pWeapon->RessolveCollisionForObject(point, point->m_pObjectA);
	m_pWeapon->RessolveCollisionForObject(point, point->m_pObjectB);
}

// The phantom is moved to the given matrix, or to the weapon's place when there is none, and looks for
// what it touches if the listener is on. A sphere that collides is first sized to the weapon.

void WeaponObjectCollision::DoPhantomCheck(unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4* matrix)
{
	using namespace SlSimdMath;
	if (m_phantom.m_pWorld == 0 || m_pWeapon == 0)
	{
		return;
	}
	if (m_collides == 1 && m_pShape != 0)
	{
		m_pShape->m_radius = m_pWeapon->m_hitRadius;
	}
	SlMatrix4 atWeapon;
	SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(atWeapon.row[0]);
	SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(atWeapon.row[1]);
	SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(atWeapon.row[2]);
	SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(atWeapon.row[3]);
	atWeapon.row[3] = m_pWeapon->m_position;
	m_phantom.SetWorldTransform(matrix != 0 ? *matrix : atWeapon);
	m_phantom.m_stateFlags |= SlCollisionObjectBase::kState_KeepInBroadphase;
	m_phantom.SetActive(m_active != 0);
	if (m_active != 0)
	{
		m_phantom.InternalCheckPairs(1);
	}
}

void WeaponObjectCollision::InitCollision(unsigned int flags)
{
	if (m_pWeapon == 0)
	{
		return;
	}
	m_phantom.SetCollisionFlags(flags);
}

// the phantom switched off, the listener on and the sphere sized to the weapon
void WeaponObjectCollision::OnCreate()
{
	m_phantom.SetActive(false);
	m_active = 1;
	if (m_pWeapon != 0)
	{
		m_pShape->m_radius = m_pWeapon->m_hitRadius;
	}
}

// the listener forgets its object and the phantom is switched off
void WeaponObjectCollision::OnDelete()
{
	m_active = 0;
	m_phantom.SetActive(false);
}

// The weapon's collision: no shape any more, its phantom taken out of the world it is in,
// its shape dropped and the phantom destroyed.
WeaponObjectCollision::~WeaponObjectCollision()
{
	m_pShape = 0;
	if (m_phantom.m_pWorld != 0)
	{
		m_phantom.m_pWorld->Remove(&m_phantom);
	}
	m_phantom.SetShape(0);
}

// A sphere of its own for the phantom, which listens through this object and goes into the world switched off.

WeaponObjectCollision::WeaponObjectCollision()
{
	m_pWeapon = 0;
	m_pShape = 0;
	m_collisionFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Trigger;
	m_collides = 1;
	m_active = 1;
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCollShapeSphere), 0x10);
	m_pShape = new (memory) SlCollShapeSphere();
	m_phantom.SetShape(m_pShape);
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::LIMEGREEN.m_packed;
	m_phantom.SetName("Weapon Collision");
	if (m_phantom.m_pListener == 0)
	{
		m_phantom.SetCollisionListener(this);
	}
	m_phantom.SetCollisionType(CollisionTypes_Weapon);
	m_phantom.SetCollisionFlags(m_collisionFlags);
	if (m_phantom.m_pShape != 0)
	{
		m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_Weapon);
		m_phantom.m_pShape->m_collisionFlags = m_collisionFlags;
	}
	m_phantom.SetActive(false);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
}

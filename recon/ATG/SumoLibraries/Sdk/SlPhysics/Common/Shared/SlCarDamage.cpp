#include "SlPhysics/Common/Shared/SlCarDamage.h"
#include "CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysicsArray.h"

#include <math.h>
#include <new>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdLength3.h"

// the body leaves the physics manager and is destroyed and freed
CarDamage::~CarDamage()
{
	SlPhysicsManager* const manager = m_pCar->m_pManager;
	if (manager != 0)
	{
		manager->RemoveBody(m_pBody);
	}
	SlPhysicsAllocator::Destruct(m_pBody);
}

// the damage body, while it is out of the world (one wheel flies off at a time); 0 while it is in use
SlBody* CarDamage::GetFreeWheelBody()
{
	if ((m_pBody->m_stateFlags & SlCollisionObjectBase::kState_Active) != 0)
	{
		return 0;
	}
	return m_pBody;
}

// detach: the wheel flies off as the free body (when it is not off already): a cylinder the size of the
// wheel, placed by the transform (the identity when none) on the car, with the car's velocity pushed 4 to
// the wheel's side (at most 5 fast) and the wheel's spin about the car's x axis, weighing 30; the wheel is
// off and stops. Otherwise the wheel's body (if any) leaves the world and the wheel is back on.
void CarDamage::SetDetachWheel(eCarWheel wheel, unsigned int detach, SlSimdMath::SlMatrix4* transform)
{
	SlBody* body = m_pWheelBodies[wheel];
	if (detach == 0)
	{
		if (body != 0)
		{
			body->SetActive(false);
			m_pWheelBodies[wheel] = 0;
			m_pCar->m_pWheels[wheel]->m_active = 1;
		}
		return;
	}
	if (body != 0)
	{
		return;
	}
	body = GetFreeWheelBody();
	if (body == 0 || body->m_pShape->m_shapeType != SlCollShape::kShape_Cylinder)
	{
		return;
	}
	SlCollShapeCylinder* const shape = static_cast<SlCollShapeCylinder*>(body->m_pShape);
	const CarWheelSetup& setup = m_pCar->m_pSetup->m_wheels[wheel];
	shape->m_axis = 0;
	shape->m_radius = setup.m_mFWheelRadiusGraphical;
	shape->m_halfHeight = setup.m_mFWheelWidth * 0.5f;

	SlSimdMath::SlMatrix4 world = transform != 0 ? *transform : g_SlMatrix4_Identity;
	SlSimdMath::MultiplyStored(world, m_pCar->m_worldTransform).Store(world);
	body->SetWorldTransform(world);

	const float side = (wheel == eCarWheel_FrontRight || wheel == eCarWheel_RearRight) ? -4.0f : 4.0f;
	SlSimdMath::SlVec velocity = SlSimdMath::SlVec(m_pCar->m_shapeTransform.row[0]) * side + m_pCar->m_velocity.m_linear;
	if (velocity.Length3() > 5.0f)
	{
		velocity = SlSimdMath::Normalise3(velocity) * 5.0f;
	}
	body->SetLinearVelocity(velocity);
	CarWheel* carWheel = m_pCar->m_pWheels[wheel];
	body->SetAngularVelocity(SlSimdMath::TransformNormal(SlSimdMath::SlVec(carWheel->m_velocity, 0.0f, 0.0f, 0.0f), m_pCar->m_shapeTransform));
	body->SetMass(30.0f);
	body->SetActive(true);

	m_pCar->m_pWheels[wheel]->m_active = 0;
	carWheel = m_pCar->m_pWheels[wheel];
	carWheel->m_velocity = 0.0f;
	carWheel->m_velocity = carWheel->ClampRotations(0.0f);
	m_pWheelBodies[wheel] = body;
}

// break: the wheel's axle bends to the camber and toe (the old ones kept, the wheel stops); otherwise a
// broken axle's toe and camber are put back
void CarDamage::SetBreakWheelAxle(eCarWheel wheel, unsigned int breakAxle, float camber, float toe)
{
	CarDamageWheel& damage = m_wheels[wheel];
	if (damage.m_restoreAxle == 0)
	{
		if (breakAxle != 0)
		{
			damage.m_restoreAxle = 1;
			damage.m_toe = m_pCar->m_pWheels[wheel]->m_toeAngle;
			damage.m_camber = m_pCar->m_pWheels[wheel]->m_camber;
			CarWheel* carWheel = m_pCar->m_pWheels[wheel];
			carWheel->m_camber = camber;
			carWheel->m_cosCamber = cosf(carWheel->m_camber);
			carWheel->m_sinCamber = sinf(carWheel->m_camber);
			carWheel = m_pCar->m_pWheels[wheel];
			carWheel->m_toeAngle = toe;
			carWheel->m_angle = toe + carWheel->m_steerAngle;
			carWheel = m_pCar->m_pWheels[wheel];
			carWheel->m_velocity = 0.0f;
			carWheel->m_velocity = carWheel->ClampRotations(0.0f);
		}
	}
	else
	{
		const float camber = damage.m_camber;
		damage.m_restoreAxle = 0;
		CarWheel* carWheel = m_pCar->m_pWheels[wheel];
		carWheel->m_camber = camber;
		carWheel->m_cosCamber = cosf(carWheel->m_camber);
		carWheel->m_sinCamber = sinf(carWheel->m_camber);
		const float toe = damage.m_toe;
		carWheel = m_pCar->m_pWheels[wheel];
		carWheel->m_toeAngle = toe;
		carWheel->m_angle = toe + carWheel->m_steerAngle;
	}
}

// apply: the car takes the damping (its own kept); otherwise the car's own damping is put back. The damage
// body takes the car's damping either way.
void CarDamage::SetApplyDamageDamping(unsigned int apply, float linearDamping, float angularDamping)
{
	if (m_restoreDamping == 0)
	{
		if (apply != 0)
		{
			m_restoreDamping = 1;
			m_savedLinearDamping = m_pCar->m_linearDamping;
			m_savedAngularDamping = m_pCar->m_angularDamping;
			m_pCar->m_angularDamping = angularDamping;
			m_pCar->m_linearDamping = linearDamping;
		}
	}
	else
	{
		m_restoreDamping = 0;
		m_pCar->m_angularDamping = m_savedAngularDamping;
		m_pCar->m_linearDamping = m_savedLinearDamping;
	}
	m_pBody->m_linearDamping = m_pCar->m_linearDamping;
	m_pBody->m_angularDamping = m_pCar->m_angularDamping;
}

// every wheel back on with its axle mended, and the car's own damping back
void CarDamage::Reset()
{
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		SetDetachWheel(static_cast<eCarWheel>(wheel), 0, 0);
		SetBreakWheelAxle(static_cast<eCarWheel>(wheel), 0, 0.0f, 0.0f);
	}
	SetApplyDamageDamping(0, 0.0f, 0.0f);
}

// the body a detached wheel flies off as: a body that overrides nothing.
// Its vtable is SlBody's own (the name is descriptive).
class CarWheelDamageBody : public SlBody
{
};

SlBody* CarDamage_CreateWheelBody()
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0x2F0, 0x10);
	if (memory == 0)
	{
		return 0;
	}
	return new (memory) CarWheelDamageBody();
}

// The damage of a car: its car, the damping and the wheels' restore states cleared, and
// the body a detached wheel flies off as: a wheel-sized cylinder shape (radius and half
// height, axis 0; restitution 0.1, friction 0.9) named "RuCarWheelDamage", its
// debug colour, kept in the broad phase and deactivated, with damping 0.8 / 0.25.
CarDamage::CarDamage(CarPhysics& car)
{
	m_pCar = &car;
	m_restoreDamping = 0;
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		m_wheels[wheel].m_restoreAxle = 0;
	}
	m_pBody = CarDamage_CreateWheelBody();
	SlCollShapeCylinder* shape = 0;
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0xE0, 0x10);
	if (memory != 0)
	{
		shape = new (memory) SlCollShapeCylinder();
	}
	shape->m_axis = 0;
	shape->m_radius = g_SlSharedFloat_0_3;
	shape->m_halfHeight = g_SlSharedFloat_0_3;
	m_pBody->SetShape(shape);
	m_pBody->m_debugColour = SlColourStatic<SlColourRGBA>::BLACK.m_packed;
	m_pBody->SetName("RuCarWheelDamage");
	m_pBody->m_stateFlags |= SlCollisionObjectBase::kState_KeepInBroadphase;
	m_pBody->SetActive(false);
	shape->m_friction = 0.9f;
	shape->m_restitution = 0.1f;
	m_pBody->m_angularDamping = 0.25f;
	m_pWheelBodies[0] = 0;
	m_pBody->m_linearDamping = 0.8f;
	m_pWheelBodies[1] = 0;
	m_pWheelBodies[2] = 0;
	m_pWheelBodies[3] = 0;
}

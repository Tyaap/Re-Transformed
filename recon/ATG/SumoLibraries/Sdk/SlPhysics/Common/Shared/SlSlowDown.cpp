#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace
{
	// the speed over the limit (m/s) across which the push blends in (k_SPEED_BLEND)
	const double k_SPEED_BLEND = 5.0;
}

void SlowDown::Reset()
{
	m_surfaceActive = 0;
	m_duration = 0.0f;
	m_decelRate = 0.0f;
	m_minSpeed = 100.0f;
}

void SlowDown::StartSlowdown(float decelRate, float duration, float minSpeed)
{
	m_duration = duration;
	m_decelRate = decelRate;
	m_minSpeed = minSpeed;
}

// the surface slowdown and the weapon slowdown (while it lasts) combined: the lower speed, the
// harder deceleration. Faster than that along the flattened forward, the body is pushed back by its
// mass times the deceleration, eased in over the first k_SPEED_BLEND of the excess (unless static).
void SlowDown::CalcAndApplyForces(float dt, const SlSimdMath::SlVector4& trackUp)
{
	using namespace SlSimdMath;
	int active = 0;
	float topSpeed = 0.0f;
	float decel = 0.0f;
	if (m_surfaceActive != 0)
	{
		active = 1;
		topSpeed = m_surfaceTopSpeed;
		decel = m_surfaceDecel;
	}
	if (m_duration > 0.0f)
	{
		m_duration = m_duration - dt;
		if (active != 0)
		{
			topSpeed = topSpeed < m_minSpeed ? topSpeed : m_minSpeed;
			decel = decel > m_decelRate ? decel : m_decelRate;
		}
		else
		{
			active = 1;
			topSpeed = m_minSpeed;
			decel = m_decelRate;
		}
	}
	if (active == 0)
	{
		return;
	}
	SlBody* const body = m_pBody;
	const SlVec up(trackUp);
	const SlVec forward(body->m_shapeTransform.row[2]);
	const SlVec direction = Normalise3(forward - SplatX(Dot3(up, forward)) * up);
	const float speed = Dot3(SlVec(body->m_velocity.m_linear), direction).X();
	if (!(topSpeed < speed))
	{
		return;
	}
	float blend = speed - topSpeed;
	if (blend < 5.0f)
	{
		const float x = static_cast<float>(blend / k_SPEED_BLEND);
		const float left = 1.0f - x;
		const float squared = left * left;
		blend = 1.0f - squared;
	}
	if (blend < 0.0f)
	{
		blend = 0.0f;
	}
	else if (blend > 1.0f)
	{
		blend = 1.0f;
	}
	const float force = body->m_mass * decel * blend;
	if (body->IsDynamic())
	{
		(SlVec::Splat(-force) * direction + SlVec(body->m_force)).Store(body->m_force);
	}
}

// its own virtual destructor
SlowDown::~SlowDown()
{
	m_pBody = 0;
}

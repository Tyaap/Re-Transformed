#include "RacerCollisionResponseSlideWall.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include <string.h>
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include <new>
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include <math.h>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The per-frame part, the contacts and the penetration solver.
// The response's state past the contacts: the chosen contact's triangle (copied from its first 0x30 bytes), a touching-a-wall
// flag, the wall hold time left (0.5 s from a touch), the time on the wall, the chosen contact, an up/down movement flag, the
// step, a point flagged 0x200 seen, and corner / another-contact-behind flags. The penetration solver follows: the push
// vector, its planes (normal, then the distance; 0x20 bytes each) and their count.

namespace
{
	const unsigned int kContactAlignment = 0x10;
	const unsigned int kInitialCapacity = 8;

	const float kNoneChosen = 3.4028235e+37f;

	const float kOpen = 3.4028235e+37f;

	const unsigned int kColour_Away = 0xC8C8C8C8;
	const unsigned int kColour_NotChosen = 0x64C8C8C8;
}

int g_RacerCollisionResponseSlideWall_PenetrationIterations = 5;      // 0x00BB4ED4 (5)

float g_RacerCollisionResponseSlideWall_HoldTime = 0.5f;                   // 0x00BB4D8C (0.5)

// Makes room for at least `capacity` contact records, keeping the ones there are.
void RacerCollisionResponseSlideWall::Reset(unsigned int capacity)
{
	if (capacity <= m_capacity)
	{
		return;
	}

	SlCollisionPoint* const contacts = static_cast<SlCollisionPoint*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(SlCollisionPoint), kContactAlignment));

	for (unsigned int i = m_capacity; i < capacity; ++i)
	{
		new (&contacts[i]) SlCollisionPoint;
	}

	if (m_pContacts != 0)
	{
		memcpy(contacts, m_pContacts, m_capacity * sizeof(SlCollisionPoint));
		if (m_pContacts != 0)
		{
			SlPhysicsAllocator::ms_pFreeFunc(m_pContacts);
		}
	}

	m_pContacts = contacts;
	m_capacity = capacity;
}

// up/down movement is allowed unless an all-star racer is driving as a car or boat
int RacerCollisionResponseSlideWall::GetAllowUpDown() const
{
	if (m_pRacer != 0 && (m_pRacer->m_statusController.m_activeStatusMask & ::status_AllStar) != 0 &&
		(m_pRacer->GetAllStarDriveMode() == ::eDriveMode_Car || m_pRacer->GetAllStarDriveMode() == ::eDriveMode_Boat))
	{
		return 0;
	}
	return m_allowUpDown;
}

// whether the other contact's triangle (the average of its three corners) lies more than 0.01
// behind the plane of this contact's triangle
int SlideWall_IsBehind(const SlSimdMath::SlVector4* triangle, const SlSimdMath::SlVector4* other)
{
	using namespace SlSimdMath;
	const SlVec a(triangle[0]);
	const SlVec b(triangle[1]);
	const SlVec normal = Normalise3(Cross3(b - a, SlVec(triangle[2]) - a));
	const SlVec offset = (SlVec(other[1]) + SlVec(other[0]) + SlVec(other[2])) * SlVec::Splat(0.33333334f) -
		(a + b + SlVec(triangle[2])) * SlVec::Splat(0.33333334f);
	const float distance = Dot3(offset, normal).X();
	return distance < -0.01f;
}

// the point's normal turned to face the body; without up/down movement the part of it pointing
// down along the up vector is taken out; normalised (zero when too short)
SlSimdMath::SlVector4 GetNormal(SlCollisionPoint* point, SlBody* body, unsigned int allowUpDown, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	SlVec normal(point->m_normal);
	if (body == point->m_pObjectB)
	{
		normal = normal * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
	}
	if (allowUpDown == 0)
	{
		const SlVec upVector(up);
		const float along = Dot3(upVector, normal).X();
		if (along < 0.0f)
		{
			normal -= along * upVector;
		}
	}
	return Normalise3(normal);
}

void RacerCollisionResponseSlideWall::Update(float dt)
{
	SlSimdMath::SlVec::Zero().Store(m_push);
	m_elapsed += dt;
	m_holdTime -= dt;
	if (m_holdTime != 0.0f && !(!(m_holdTime < 0.0f)))
	{
		m_holdTime = 0.0f;
		m_directions = 0;
	}
	m_numContacts = 0;
	m_step = dt;
}

// ChooseBest: of the contacts the vehicle is driving into (velocity against the contact's normal; without up/down movement the
// velocity's vertical part is ignored) the one met most squarely becomes the wall, its triangle copied. A contact within 45
// degrees of the best so far competes on its depth weighted by how close the angles are. Touching a wall restarts the hold
// time and, coming from none, the wall timer. Contacts on both sides of the vehicle (or above and below it) make a corner; a
// contact behind the chosen wall's plane sets the behind flag.
void RacerCollisionResponseSlideWall::ChooseBest(const RacerCollisionResponseSlideWall::Input& input, RacerCollisionResponseSlideWall::Output& output, const RacerParamsCollision::WallParams&)
{
	using namespace SlSimdMath;
	float bestDepth = 0.0f;
	float best = kNoneChosen;
	const float holdBefore = m_holdTime;
	m_pChosen = 0;
	m_touching = 0;
	m_planeCount = 0;
	m_corner = 0;
	m_behind = 0;
	const SlVec up(input.m_up);
	SlBody* const body = input.m_pBody;
	// the sides contacts were found on: 4 right, 8 left, 1 above, 2 below
	unsigned int sides = 0;
	for (unsigned int i = 0; i < m_numContacts; ++i)
	{
		SlCollisionPoint* const contact = &m_pContacts[i];
		const SlVec normal(GetNormal(contact, body, GetAllowUpDown(), input.m_up));
		if (!(Dot3(normal, normal).X() > 0.0f))
		{
			continue;
		}
		// which side of the vehicle the contact is on, and which way it faces
		const SlVector4& forward = body->m_shapeTransform.row[2];
		const SlVec side = Normalise3(Cross3(up, SlVec(forward)));
		const SlVec offset = SlVec(contact->m_worldA) - body->m_shapeTransform.row[3];
		const float sideOffset = Dot3(offset, side).X();
		const float sideFacing = Dot3(side, normal).X();
		if (sideOffset > 0.0f && sideFacing < 0.0f)
		{
			sides |= 4;
		}
		else if (sideOffset < 0.0f && sideFacing > 0.0f)
		{
			sides |= 8;
		}
		if (GetAllowUpDown() != 0)
		{
			const float upOffset = Dot3(offset, up).X();
			const float upFacing = Dot3(normal, up).X();
			if (fabsf(upFacing) > 0.02f)
			{
				if (upOffset > 0.0f && upFacing < 0.0f)
				{
					sides |= 1;
				}
				else if (upOffset < 0.0f && upFacing > 0.0f)
				{
					sides |= 2;
				}
			}
		}
		const SlVec moving(output.m_velocity);
		if (!(Dot3(moving, normal).X() < 0.0f))
		{
			continue;
		}
		SlVec direction = moving;
		if (GetAllowUpDown() == 0)
		{
			direction = moving - Dot3Splat(moving, up) * up;
		}
		const float approach = Dot3(Normalise3(direction), normal).X();
		int choose = best == kNoneChosen;
		if (best != kNoneChosen)
		{
			const float apart = fabsf(acosf(best < -1.0f ? -1.0f : (best > 0.0f ? 0.0f : best)) - acosf(approach < -1.0f ? -1.0f : (approach > 0.0f ? 0.0f : approach))) / kQuarterPi;
			const float closeness = 1.0f - (apart < 0.0f ? 0.0f : (apart > 1.0f ? 1.0f : apart));
			const float depth = contact->m_depth;
			if (approach < best && !(closeness < 1.0f))
			{
				choose = 1;
			}
			else if (best <= approach)
			{
				choose = bestDepth < closeness * depth;
			}
			else
			{
				choose = bestDepth * closeness < depth;
			}
		}
		if (choose != 0)
		{
			m_pChosen = contact;
			bestDepth = contact->m_depth;
			m_triangle[0] = contact->m_triangle[0];
			m_triangle[1] = contact->m_triangle[1];
			m_triangle[2] = contact->m_triangle[2];
			best = approach;
		}
		m_holdTime = g_RacerCollisionResponseSlideWall_HoldTime;
		if (holdBefore == 0.0f)
		{
			m_elapsed = 0.0f;
			m_touching = 1;
			m_flaggedPoint = 0;
		}
	}
	if (((sides & 4) != 0 && (sides & 8) != 0) || ((sides & 1) != 0 && (sides & 2) != 0))
	{
		m_corner = 1;
	}
	for (unsigned int i = 0; i < m_numContacts; ++i)
	{
		const SlCollisionPoint* const contact = &m_pContacts[i];
		if (contact != m_pChosen &&
			SlideWall_IsBehind(m_triangle, contact->m_triangle) != 0)
		{
			m_behind = 1;
			return;
		}
	}
}

// the materials the vehicle slides along in its current form (none it is not interested in)
unsigned int RacerCollisionResponseSlideWall::GetFlagsForSideways(SlBody* body) const
{
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
	const unsigned int interested = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer);
	const unsigned int allStar = racer->m_statusController.m_activeStatusMask & ::status_AllStar;
	const int form = allStar != 0 ? racer->GetAllStarDriveMode() : racer->m_driveMode;
	unsigned int materials = 0;
	switch (form)
	{
	case ::eDriveMode_Car:
	case ::eDriveMode_Boat:
		materials = 4;
		break;
	case ::eDriveMode_Plane:
		materials = 9;
		break;
	}
	if (allStar != 0)
	{
		materials |= 0x200000;
	}
	return (materials & interested) != 0 ? materials : 0;
}

// with a wall chosen, the push vector relaxed against every plane in turn, a fixed number of passes:
// push += (distance - plane . push) * plane
void RacerCollisionResponseSlideWall::UpdatePenetration(SlBody*, SlSimdMath::SlVector4*)
{
	using namespace SlSimdMath;
	if (m_pChosen == 0)
	{
		return;
	}
	for (int pass = g_RacerCollisionResponseSlideWall_PenetrationIterations; pass != 0; --pass)
	{
		for (unsigned int i = 0; i < m_planeCount; ++i)
		{
			const RacerSlideWallPlane& plane = m_planes[i];
			const SlVec normal(plane.m_normal);
			const SlVec push(m_push);
			const float error = plane.m_distance - Dot3(normal, push).X();
			(push + error * normal).Store(m_push);
		}
	}
}

unsigned int RacerCollisionResponseSlideWall::GetDirectionSlide(SlBody* body, SlCollisionPoint* point, const SlSimdMath::SlVector4& up,
	const SlSimdMath::SlVector4& direction)
{
	static unsigned int k_NUM_TESTS = 5;                                    // 0x00BB4EE8
	static float k_TEST_INTERVAL = 5.0f;                                    // 0x00BB4EE4
	static float k_LOOK_AHEAD = 15.0f;                                      // 0x00BB4ED8
	static float k_MIN_PITCH = 0.7853982f;                                  // 0x00BB4EE0
	static float k_MAX_PITCH = 0.9599311f;                                  // 0x00BB4EDC
	using namespace SlSimdMath;
	if (GetAllowUpDown() == 0)
	{
		return kSlideWall_Right | kSlideWall_Left;
	}
	SlCollisionRay* const ray = &RaceHandler::GetCarWithPhysicsBody(body)->m_collisionRay;
	const SlVec start = SlVec(body->m_shapeTransform.row[3]) - SlVec(body->m_velocity.m_linear) * m_step;
	const SlVec normal(GetNormal(point, body, 1, up));
	const SlVec side = Normalise3(Cross3(SlVec(up), SlVec(direction)));
	const SlVec across = Normalise3(Cross3(SlVec(direction), side));
	SlVector4 ways[4];
	side.Store(ways[0]);
	(side * SlVec(-1.0f, -1.0f, -1.0f, -1.0f)).Store(ways[1]);
	across.Store(ways[2]);
	(across * SlVec(-1.0f, -1.0f, -1.0f, -1.0f)).Store(ways[3]);

	// how far each way is free
	float room[4] = { kOpen, kOpen, kOpen, kOpen };
	const float range = static_cast<float>(k_NUM_TESTS) * k_TEST_INTERVAL;
	SlVector4 from;
	start.Store(from);
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlVector4 along;
		(SlVec(ways[i]) * range).Store(along);
		const unsigned int flags = GetFlagsForSideways(body);
		if (ray->RayCast(from, along, 0xFFFFFFFF, body, 0, 0.0f, flags) != 0)
		{
			const SlCollisionRayCastResult* const result = ray->m_pResults;
			if ((result->m_material[0] & flags) != 0)
			{
				room[i] = result->m_distance * range;
			}
		}
	}
	WaterSurfaceProperties water(1);
	SlSimdFloat reach;
	reach.m_value = _mm_set_ss(range);
	if (Racer::GetWaterProperties(from, reach, water) != 0 && -water.m_depth < room[3])
	{
		room[3] = -water.m_depth;
	}

	// a steep wall: the sideways ways and the one up or down it faces are shortened
	const SlVec upVector(up);
	float pitch = Dot3(normal, upVector).X();
	pitch = pitch < -1.0f ? -1.0f : (pitch > 1.0f ? 1.0f : pitch);
	pitch = fabsf(asinf(pitch));
	if (k_MIN_PITCH < pitch)
	{
		float steep = (pitch - k_MIN_PITCH) /
			(k_MAX_PITCH - k_MIN_PITCH);
		if (!(steep < 1.0f))
		{
			steep = 1.0f;
		}
		const float keep = 1.0f - steep;
		if (range < room[0])
		{
			room[0] = range;
		}
		if (range < room[1])
		{
			room[1] = range;
		}
		room[0] *= keep;
		room[1] *= keep;
		float climb = Dot3(upVector, SlVec(direction)).X();
		climb = climb < -1.0f ? -1.0f : (climb > 1.0f ? 1.0f : climb);
		const int facing = !(asinf(climb) < 0.0f) ? 2 : 3;
		room[facing] = (!(range < room[facing]) ? room[facing] : range) * keep;
	}

	// stepping out along each way, look ahead for the wall
	SlVector4 ahead;
	(SlVec(direction) * k_LOOK_AHEAD).Store(ahead);
	for (unsigned int test = 0; test < k_NUM_TESTS;)
	{
		++test;
		const float distance = static_cast<float>(test) * k_TEST_INTERVAL;
		float blocked[4];
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (!(distance < room[i]))
			{
				blocked[i] = 0.0f;
				continue;
			}
			SlVector4 probe;
			(SlVec(ways[i]) * distance + start).Store(probe);
			float hit = kOpen;
			const unsigned int flags = GetFlagsForSideways(body);
			if (ray->RayCast(probe, ahead, 0xFFFFFFFF, body, 0, 0.0f, flags) != 0)
			{
				const SlCollisionRayCastResult* const result = ray->m_pResults;
				if ((result->m_material[0] & flags) != 0)
				{
					hit = result->m_distance * k_LOOK_AHEAD;
				}
			}
			blocked[i] = hit;
		}
		unsigned int open = 0;
		if (blocked[0] == kOpen)
		{
			open = kSlideWall_Right;
		}
		if (blocked[1] == kOpen)
		{
			open |= kSlideWall_Left;
		}
		if (open != 0)
		{
			return open;
		}
		if (blocked[2] == kOpen)
		{
			open = kSlideWall_Up;
		}
		if (blocked[3] == kOpen)
		{
			open |= kSlideWall_Down;
		}
		if (open != 0)
		{
			return open;
		}
	}
	return kSlideWall_Right | kSlideWall_Left;
}

void RacerCollisionResponseSlideWall::ResetAll()
{
	m_holdTime = 0.0f;
	m_elapsed = 0.0f;
	m_pChosen = 0;
	m_step = 0.0f;
	m_touching = 0;
	m_sliding = 0;
	m_directions = 0;
	m_flaggedPoint = 0;
	m_numContacts = 0;
	Reset(8);
	SlSimdMath::SlVector4& vector = m_push;
	vector[0] = 0.0f;
	vector[1] = 0.0f;
	vector[2] = 0.0f;
	vector[3] = 0.0f;
}

void RacerCollisionResponseSlideWall::Process(const RacerCollisionResponseSlideWall::Input& input, RacerCollisionResponseSlideWall::Output& output, const SlBodyTimeStep& step,
	const RacerParamsCollision::WallParams& params)
{
	static float k_MUL = 1.0f;                                              // 0x00BB4EEC
	using namespace SlSimdMath;
	if (params.m_enable == 0)
	{
		return;
	}
	const float speed = input.m_scrapeTime;
	SlBody* const body = input.m_pBody;
	const SlVec up(input.m_up);
	SlVector4 upStored;
	up.Store(upStored);
	// the sliding axis is kept from one contact to the next
	SlVec axis(0.0f, 0.0f, 0.0f, 0.0f);
	for (unsigned int i = 0; i < m_numContacts; ++i)
	{
		SlCollisionPoint* const contact = &m_pContacts[i];

		// where the vehicle is steering: its forward axis turned by the steering angle about its up axis
		const float half = -input.m_steerAngle * 0.5f;
		const float w = cosf(half);
		const SlVector4 turn = SetW(SlVec(body->m_shapeTransform.row[1]) * sinf(half), SlVec::Splat(w));
		const SlVector4& q = turn;
		const float x2 = q.X() + q.X(), y2 = q.Y() + q.Y(), z2 = q.Z() + q.Z();
		const float a = z2 * q.X() + w * y2;
		const float b = z2 * q.Y() - x2 * w;
		const float c = 1.0f - (y2 * q.Y() + x2 * q.X());
		const SlVec steered = Transform(SlVec(a, b, c, 0.0f), body->m_shapeTransform);
		SlVector4 steeredStored;
		steered.Store(steeredStored);

		const SlVec normal(GetNormal(contact, body, GetAllowUpDown(), upStored));
		SlVec velocity(output.m_velocity);
		const float mph = Sqrt(Dot3(velocity, velocity)).X() * kMetresPerSecondToMph;
		const float low = params.m_minSpeedMph;
		const float high = params.m_maxSpeedMph;
		float fast = 0.0f;
		if (high < mph)
		{
			fast = 1.0f;
		}
		else if (low < mph && low < high)
		{
			fast = (mph - low) / (high - low);
		}
		if (static_cast<int>(m_corner) != 0)
		{
			const float into = Dot3(normal, velocity).X();
			velocity = velocity - normal * (into < 0.0f ? into : 0.0f);
			velocity.Store(output.m_velocity);
		}

		if (m_pChosen != contact)
		{
			contact->m_debugColour = kColour_NotChosen;
		}
		else if (!(Dot3(normal, SlVec(output.m_velocity)).X() < 0.0f))
		{
			contact->m_debugColour = kColour_Away;
		}
		else
		{
			velocity = SlVec(output.m_velocity);
			float angle = Dot3(SlVec(body->m_shapeTransform.row[2]), normal).X();
			angle = angle < -1.0f ? -1.0f : (angle > 1.0f ? 1.0f : angle);
			angle = asinf(fabsf(angle)) * kRadiansToDegrees;

			// slowing on the wall, less for walls met at a shallow angle
			if (params.m_scrapeSlowdown != 0 && params.m_scrapeMinTime < speed)
			{
				float slow = 0.0f;
				float minSpeed = params.m_scrapeMinSpeed;
				float amount = params.m_scrapeFrictionMul;
				const float angleLow = params.m_scrapeMinAngleDegs;
				const float angleHigh = params.m_scrapeMaxAngleDegs;
				if (angleLow < angle && angleHigh - angleLow > 0.0f)
				{
					float keep = (angle - angleLow) / (angleHigh - angleLow);
					keep = keep < 0.0f ? 0.0f : (keep > 1.0f ? 1.0f : keep);
					keep = 1.0f - keep;
					minSpeed = keep * minSpeed;
					amount = keep * params.m_scrapeFrictionMul + (1.0f - keep);
				}
				if (minSpeed < Sqrt(Dot3(velocity, velocity)).X() * kMetresPerSecondToMph)
				{
					const float range = params.m_scrapeMaxTime - params.m_scrapeMinTime;
					if (range <= 0.0f)
					{
						slow = amount;
					}
					else
					{
						const float t = (speed - params.m_scrapeMinTime) / range;
						slow = t < 0.0f ? amount * 0.0f : (t > 1.0f ? 1.0f : t) * amount;
					}
				}
				(velocity * (1.0f - step.m_timeStep * slow)).Store(output.m_velocity);
			}
			if (params.m_impactSlowdown != 0 && m_touching != 0)
			{
				const float ratio = SlUnitRatio(angle, params.m_impactAngleForMinSlowDegs, params.m_impactAngleForMaxSlowDegs);
				(SlVec(output.m_velocity) * (1.0f - ratio * params.m_impactSlowdownMul)).Store(output.m_velocity);
			}
			// bouncing off: the part of the velocity into the wall (plus 2) taken back out
			if (params.m_impactPostSlowdown != 0)
			{
				velocity = SlVec(output.m_velocity);
				float into = Dot3(normal, velocity).X() + 2.0f;
				if (into >= 0.0f)
				{
					into = 0.0f;
				}
				const SlVec bounce = normal * into;
				float ratio = SlUnitRatio(m_elapsed - params.m_impactSlideTime, 0.0f,
					params.m_impactPostSlideSpeedLossTime);
				if (ratio < input.m_holdBack)
				{
					ratio = input.m_holdBack;
				}
				(velocity - bounce * ratio).Store(output.m_velocity);
			}

			// which way to slide: freshly touched walls are tested again
			if (m_touching != 0)
			{
				m_sliding = 1;
				m_directions = GetDirectionSlide(body, contact, upStored, steeredStored);
			}
			const unsigned int open = m_directions;
			int onlyUp = (open & kSlideWall_Up) != 0 && (open & kSlideWall_Down) == 0;
			int onlyDown = (open & kSlideWall_Down) != 0 && (open & kSlideWall_Up) == 0;
			int onlyRight = (open & kSlideWall_Right) != 0 && (open & kSlideWall_Left) == 0;
			int onlyLeft = (open & kSlideWall_Left) != 0 && (open & kSlideWall_Right) == 0;
			int steer = 1;
			int push = 1;
			SlVec slide;
			if ((open & (kSlideWall_Right | kSlideWall_Left)) != 0)
			{
				slide = Cross3(up, normal);
				if (m_touching != 0 && (open & kSlideWall_Right) != 0 && (open & kSlideWall_Left) != 0)
				{
					// both ways open: the one the vehicle is steering towards
					if (Dot3(slide, steered).X() < 0.0f)
					{
						onlyRight = 1;
						m_directions = kSlideWall_Right;
					}
					else
					{
						onlyLeft = 1;
						m_directions = kSlideWall_Left;
					}
				}
				if (onlyRight != 0)
				{
					slide = slide * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
				}
				steer = Dot3(slide, steered).X() < 0.0f ? 0 : 1;
			}
			else if ((open & (kSlideWall_Up | kSlideWall_Down)) != 0)
			{
				slide = up;
				if (m_touching != 0 && (open & kSlideWall_Up) != 0 && (open & kSlideWall_Down) != 0)
				{
					// both ways open (the original measures the up vector against itself, so up wins)
					if (Dot3(up, up).X() < 0.0f)
					{
						onlyDown = 1;
						m_directions = kSlideWall_Down;
					}
					else
					{
						onlyUp = 1;
						m_directions = kSlideWall_Up;
					}
				}
				if (onlyDown != 0)
				{
					slide = up * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
				}
				if (static_cast<int>(m_flaggedPoint) != 0 && onlyDown != 0)
				{
					steer = 0;
					push = 0;
				}
				if (Dot3(slide - Dot3Splat(slide, normal) * normal, steered).X() < 0.0f)
				{
					steer = 0;
				}
			}
			else
			{
				m_sliding = 0;
				slide = steered;
			}

			if (m_sliding != 0)
			{
				const SlVec slideDirection = Normalise3(slide);
				// the axis the vehicle turns about to follow the slide
				if (onlyRight != 0)
				{
					axis = up;
				}
				else if (onlyLeft != 0)
				{
					axis = up * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
				}
				else if (onlyUp != 0 || onlyDown != 0)
				{
					axis = Cross3(steered, slideDirection);
				}
				axis = Normalise3(axis);

				if (steer != 0 && params.m_extraTurn != 0 && Dot3(normal, steered).X() < 0.0f)
				{
					float build = SlUnitRatio(m_elapsed, 0.0f, params.m_turnFadeInTime);
					build = build < 0.0f ? 0.0f : (build > 1.0f ? 1.0f : build);
					const float most = (params.m_turnRateAtMin * (1.0f - fast) + params.m_turnRateAtMax * fast) *
						kDegreesToRadians * build;
					float turn = (1.0f - input.m_holdBack) * most;
					const float side = input.m_stickSide;
					const float vertical = input.m_stickUp;
					if ((onlyRight != 0 && side < 0.0f) || (onlyLeft != 0 && side > 0.0f))
					{
						turn *= 1.0f - fabsf(side);
					}
					else if ((onlyUp != 0 && vertical < 0.0f) || (onlyDown != 0 && vertical > 0.0f))
					{
						turn *= 1.0f - fabsf(vertical);
					}
					const SlVec flat = steered - Dot3Splat(steered, axis) * axis;
					const float spin = Dot3(SlVec(output.m_angularVelocity), axis).X();
					float amount = Dot3(slideDirection, flat).X();
					amount = amount < -1.0f ? -1.0f : (amount > 1.0f ? 1.0f : amount);
					amount = acosf(amount) * turn - fabsf(spin);
					if (!(amount > 0.0f))   // a NaN amount turns nothing
					{
						amount = 0.0f;
					}
					(axis * amount + SlVec(output.m_angularVelocity)).Store(output.m_angularVelocity);
				}

				// pushed along the slide by the speed it had into the wall
				if (push != 0 && params.m_impactSlide != 0)
				{
					const SlVec moving(output.m_velocity);
					if (Dot3(steered, moving).X() > 0.0f && Dot3(normal, steered).X() < 0.0f)
					{
						SlVec along = moving;
						if (GetAllowUpDown() == 0)
						{
							along = moving - Dot3Splat(up, moving) * up;
						}
						const SlVec into = Dot3Splat(normal, along) * normal;
						const SlVec shove = slideDirection * Sqrt(Dot3(into, into)).X();
						float ratio = SlUnitRatio(m_elapsed, 0.0f, params.m_impactSlideTime);
						ratio = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
						const float scale = (1.0f - input.m_holdBack) * (1.0f - ratio);
						(shove * scale + m_push).Store(m_push);
					}
				}
				contact->m_debugColour = SlColourStatic<SlColourRGBA>::CYAN.m_packed;
			}
		}

		// the penetration planes
		const SlCollisionPoint* const chosen = m_pChosen;
		if (chosen == 0)
		{
			continue;
		}
		if (chosen == contact || SlideWall_IsBehind(m_triangle, contact->m_triangle) == 0)
		{
			const float into = Dot3(normal, SlVec(output.m_velocity)).X();
			if (into < 0.0f || chosen == contact)
			{
				const float floor = contact->m_depth * step.m_inverseTimeStep;
				float target = -(into < 0.0f ? into : 0.0f) * k_MUL;
				if (target < floor)
				{
					target = floor;
				}
				if (static_cast<int>(m_behind) != 0)
				{
					const SlVector4& on = body == contact->m_pObjectB ? contact->m_worldA : contact->m_worldB;
					const float gap = input.m_clearance -
						Dot3(SlVec(body->m_shapeTransform.row[3]) - SlVec(on), normal).X();
					if (gap > 0.0f)
					{
						const float keep = gap * fast * step.m_inverseTimeStep;
						if (!(keep < target))
						{
							target = keep;
						}
					}
				}
				const unsigned int planes = m_planeCount;
				if (planes < 10)
				{
					RacerSlideWallPlane& plane = m_planes[planes];
					plane.m_distance = target;
					normal.Store(plane.m_normal);
					++m_planeCount;
				}
				const SlVec current(m_push);
				(normal * (target - Dot3(normal, current).X()) + current).Store(m_push);
			}
		}
		contact->m_impulseScale[0] = 0.0f;
		contact->m_impulseScale[1] = 0.0f;
		contact->m_impulseScale[2] = 0.0f;
		contact->m_impulseScale[3] = 0.0f;
	}
}

void RacerCollisionResponseSlideWall::PostSolve(const RacerCollisionResponseSlideWall::Input* input, RacerCollisionResponseSlideWall::Output* output, const RacerParamsCollision::WallParams* params,
	const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	if (input->m_pBody == 0)
	{
		return;
	}
	ChooseBest(*input, *output, *params);
	Process(*input, *output, step, *params);
	UpdatePenetration(input->m_pBody, &output->m_velocity);
	const SlVec moving = SlVec(input->m_pBody->m_correction.m_linear) + SlVec(input->m_pBody->m_impulseVelocity.m_linear);
	const SlVec push(m_push);
	const float lengthSquared = Dot3(push, push).X();
	const float inverse = InvLengthOrZero(lengthSquared);
	const float length = lengthSquared * inverse;
	(push * inverse).Store(m_push);
	if (!(length > 0.0f))
	{
		return;
	}
	float along = Dot3(SlVec(m_push), moving).X();
	if (along < 0.0f)
	{
		along = 0.0f;
	}
	else if (length < along)
	{
		along = length;
	}
	(SlVec(m_push) * (length - along)).Store(m_push);
	(SlVec(m_push) + input->m_pBody->m_correction.m_linear).Store(input->m_pBody->m_correction.m_linear);
	SlVec::Zero().Store(m_push);
}

RacerCollisionResponseSlideWall::RacerCollisionResponseSlideWall(unsigned int flag, Racer* racer)
{
	m_pContacts = 0;
	m_capacity = 0;
	m_holdTime = 0;
	m_elapsed = 0;
	m_step = 0;
	m_pRacer = racer;
	m_pChosen = 0;
	m_touching = 0;
	m_sliding = 0;
	m_allowUpDown = (flag == 0);
	m_directions = 0;
	m_flaggedPoint = 0;
	m_numContacts = 0;

	Reset(kInitialCapacity);

	m_push.X() = 0.0f;
	m_push.Y() = 0.0f;
	m_push.Z() = 0.0f;
	m_push.W() = 0.0f;
}

RacerCollisionResponseSlideWall::~RacerCollisionResponseSlideWall()
{
	if (m_pContacts != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pContacts);
	}
	m_numContacts = 0;
	m_capacity = 0;
	m_pContacts = 0;
}

// the solver's points that the vehicle slides along (their material is one the vehicle is
// interested in for its current form) become this response's contacts; the solver itself then
// ignores them (marked handled, their impulses cleared)
void RacerCollisionResponseSlideWall::SolverIterate(SlCollisionResult* result, SlBody* body)
{
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint* const point = &result->m_points.m_pData[i];
		const unsigned int material = point->m_material[0];
		Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
		const unsigned int interested = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer);
		const unsigned int allStar = racer->m_statusController.m_activeStatusMask & ::status_AllStar;
		const int form = allStar != 0 ? racer->GetAllStarDriveMode() : racer->m_driveMode;
		unsigned int materials = 0;
		switch (form)
		{
		case ::eDriveMode_Car:
		case ::eDriveMode_Boat:
			materials = 4;
			break;
		case ::eDriveMode_Plane:
			materials = 9;
			break;
		}
		if (allStar != 0)
		{
			materials |= 0x200000;
		}
		if ((material & ((materials & interested) != 0 ? materials : 0)) != 0)
		{
			const unsigned int flags = point->m_material[0] & 0xFFFEFFFF;
			int slides = 1;
			if ((flags & 0x1C00) != 0 && (flags & 0xC) != 0)
			{
				slides = 0;
			}
			if (point->m_onTriangle != 0 && slides)
			{
				if (m_capacity == 0)
				{
					Reset(0x20);
				}
				else if (m_numContacts >= m_capacity)
				{
					Reset(m_capacity * 2);
				}
				++m_numContacts;
				m_pContacts[m_numContacts - 1] = *point;
				point->m_impulseScale[0] = 0.0f;
				point->m_invalid = 1;
				point->m_impulseScale[1] = 0.0f;
				point->m_impulseScale[2] = 0.0f;
				point->m_impulseScale[3] = 0.0f;
				point->m_debugColour = SlColourStatic<SlColourRGBA>::CYAN.m_packed;
			}
		}
		if ((point->m_material[0] & 0x200) != 0)
		{
			m_flaggedPoint = 1;
		}
	}
}

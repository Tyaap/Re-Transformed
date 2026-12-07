// Saves/loads the "AssistedJump" tuning values (six floats and the jump time out), each with its
// allowed range and step, into the globals the jump assist reads.
// The g_JumpAssist_* names are descriptive (the globals have
// no symbols); the XML names are the original strings. The range/step constants are taken from the
// call arguments.
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "JumpAssist.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlXML.h"
#include "NavTrackMarker.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

float JumpAssist::ms_fJumpTimeOut = 0.5f;              // 0x00B90EFC
float JumpAssist::ms_fMaxSpeedLoss = 0.15f;             // 0x00B90FBC
float JumpAssist::ms_fMinGravityScale = 0.8f;                            // 0x00B91028
float JumpAssist::ms_fMaxGravityScale = 2.0f;                            // 0x00B9102C
float JumpAssist::ms_fGravityIncreaseDeadzone = 0.1f;                    // 0x00B91030
float JumpAssist::ms_fGravityIncreaseScale = 0.5f;     // 0x00B91034

// The racer's assist: no jump in progress, no timers.
JumpAssist::JumpAssist(Racer* racer)
{
	m_timeOut = 0.0f;
	m_pRacer = racer;
	m_speed = 0.0f;
	m_height = 0.0f;
	m_pMarker = 0;
	m_assisting = 0;
}

// A racer moving along its waypoint link, whose link starts at a waypoint with an enabled jump marker,
// takes that jump: the first time its height above the marker, always the time out and its flat speed.
void JumpAssist::CheckForJump(float)
{
	const Siff::NavData::NavWaypointLink* const link = m_pRacer->m_lineTracker.m_location.m_pLink;
	if (link == 0)
	{
		return;
	}
	const float along = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pRacer->GetLinVelocity()), SlSimdMath::SlVec(link->m_direction)).X();
	if (along < 0.0f)
	{
		return;
	}
	const Siff::NavData::NavWaypoint* const waypoint = link->m_pFrom;
	Siff::NavData::NavTrackMarker* marker = 0;
	for (unsigned int i = 0; ; ++i)
	{
		if (i >= waypoint->m_trackMarkerCount)
		{
			return;
		}
		marker = waypoint->m_pTrackMarkers[i];
		if (marker->m_type == Siff::NavData::NavTrackMarker::eType_Jump && (marker->m_flags & 1) != 0)
		{
			break;
		}
	}
	SlSimdMath::SlVector4 velocity = m_pRacer->GetLinVelocity();
	velocity.Y() = 0.0f;
	const float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity))).X();
	if (m_pMarker != marker)
	{
		m_pMarker = marker;
		m_height = m_pRacer->GetPhysPosition().Y() - marker->m_position.Y();
	}
	m_timeOut = ms_fJumpTimeOut;
	m_speed = speed;
}

void JumpAssist::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "AssistedJump", flags, 1);
	SlXML::AccessGap(group, "Assisted_Jump", flags);

	SlXML::AccessF32(group, "Jump_Time_Out", &JumpAssist::ms_fJumpTimeOut, flags, 0.0f, 2.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Speed_Loss", &JumpAssist::ms_fMaxSpeedLoss, flags, 0.0f, 1.0f, 0.05f);
	SlXML::AccessF32(group, "Min_Gravity_Scale", &JumpAssist::ms_fMinGravityScale, flags, 0.0f, 1.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Gravity_Scale", &JumpAssist::ms_fMaxGravityScale, flags, 1.0f, 2.5f, 0.05f);
	SlXML::AccessF32(group, "Gravity_Increase_Deadzone", &JumpAssist::ms_fGravityIncreaseDeadzone, flags, 0.0f, 0.5f, 0.01f);
	SlXML::AccessF32(group, "Gravity_Increase_Scale", &JumpAssist::ms_fGravityIncreaseScale, flags, 0.0f, 1.0f, 0.01f);
}

JumpAssist::~JumpAssist()
{
}

// The gravity that brings the car to the target's height when it has covered the flat distance at its
// flat speed. A landing that takes more than normal gravity is eased (past a deadzone, up to the
// maximum); needing no more than normal after that, or less than the minimum, fails the assist and
// leaves gravity alone. With no speed or no fall, gravity is normal again.
void JumpAssist::UpdateGravityScale(const SlSimdMath::SlVector4& offset, const SlSimdMath::SlVector4& target, unsigned int* pFailed)
{
	using namespace SlSimdMath;
	const SlSimdMath::SlVector4 position(SlVec(m_pRacer->GetPhysPosition()));
	CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	const float worldGravity = car->m_pManager != 0 ? car->m_pManager->m_gravityScale : 1.0f;
	const float gravity = car->m_inverseMassScale * -9.81f * worldGravity;
	const float inverseMass = car->m_inverseMass;
	const float downforce = car->m_pAerodynamics->CalculateDownforce() * inverseMass;
	const float fall = downforce + gravity;
	SlVector4 velocity = m_pRacer->GetLinVelocity();
	const float climb = velocity.Y();
	velocity.Y() = 0.0f;
	const float speed = Sqrt(LengthSq3(SlVec(velocity))).X();
	if (!(speed > 0.1f) || !(fabs(fall) > 0.01f))
	{
		car->m_inverseMassScale = 1.0f;
		return;
	}
	const float time = Sqrt(LengthSq3(SlVec(offset))).X() / speed;
	const float drop = climb * time;
	const float height = drop + position.Y();
	const float rise = target.Y() - height;
	const float timeSq = time * time;
	const float accel = (rise + rise) / timeSq;
	float scale = accel / fall;
	if (scale > 1.0f)
	{
		const float eased = ms_fGravityIncreaseScale * (scale - ms_fGravityIncreaseDeadzone - 1.0f) + 1.0f;
		scale = eased < ms_fMaxGravityScale ? eased : ms_fMaxGravityScale;
		*pFailed |= scale <= 1.0f;
	}
	*pFailed |= ms_fMinGravityScale > scale;
	if (*pFailed == 0)
	{
		car->m_inverseMassScale = scale;
		m_assisting = 1;
	}
}

// In the jump: the target is the marker's linked marker, raised by the height the car took off at. The
// jump ends when the time on the ground runs out, the car lost too much flat speed, it has passed the
// target or the gravity would not do; gravity is then normal again.
void JumpAssist::ProcessJump(float dt)
{
	using namespace SlSimdMath;
	SlVector4 target(m_pMarker->m_pLinkedMarker->m_position);
	target.Y() = fabs(m_height) + target.Y();
	unsigned int failed = 0;
	SlVector4 offset;
	(SlVec(target) - SlVec(m_pRacer->GetPhysPosition())).Store(&offset.X());
	offset.Y() = 0.0f;
	if (m_assisting == 0)
	{
		UpdateGravityScale(offset, target, &failed);
	}
	Normalise3(SlVec(m_pRacer->GetLinVelocity()));   // (its result is not used)
	Racer* const racer = m_pRacer;
	m_timeOut = racer->m_airTime == 0.0f ? m_timeOut - dt : 0.0f;
	if (m_timeOut <= 0.0f && racer->m_airTime == 0.0f)
	{
		failed = 1;
	}
	SlVector4 flat = racer->GetLinVelocity();
	flat.Y() = 0.0f;
	const SlVec flatVelocity(flat);
	const SlVec lengthSq = LengthSq3(flatVelocity);
	const SlVec direction = Normalise3(flatVelocity);
	const float speed = lengthSq.X() * InvLength(lengthSq).X();
	if (speed < (1.0f - ms_fMaxSpeedLoss) * m_speed)
	{
		failed = 1;
	}
	if (Dot3(direction, SlVec(offset)).X() < 0.0f || failed != 0)
	{
		static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_inverseMassScale = 1.0f;
		m_pMarker = 0;
		m_assisting = 0;
	}
}

// The assist runs only while the racer drives the car: a jump in progress is flown, otherwise it
// looks for one.
void JumpAssist::Update(float dt)
{
	if (m_pRacer->m_driveMode != ::eDriveMode_Car)
	{
		return;
	}
	if (m_pMarker != 0 && m_pMarker->m_pLinkedMarker != 0)
	{
		ProcessJump(dt);
		return;
	}
	CheckForJump(dt);
}

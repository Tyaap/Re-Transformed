#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "NovicePilotsAid.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/SlXML.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/User.h"
#include "BehaviourAIPlaneTrack.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <new>
#include <malloc.h>

class SlXMLAttribute;

namespace
{
	const float kUnsetSize = -1.0f;
	const float kStepsPerSecond = 60.0f;  // not in the original: the settings with a step an update are for 60 a second

	const unsigned int kNumMarkers = 32;

	const int kMarkerCount = 32;

	class SlCoreDebugRenderer
	{
	public:
		virtual void Slot0() = 0;
		virtual void Slot1() = 0;
		virtual void Slot2() = 0;
		virtual void Slot3() = 0;
		virtual void Slot4() = 0;
		virtual void DrawTriangles(const SlSimdMath::SlVector4* vertices, const unsigned int* colours, unsigned int count) = 0;

		static SlCoreDebugRenderer* ms_renderer;  // 0x00E9A990
	};
}

// The novice pilot's aid tuning (the "NovicePilotsAid" group): the saved XML values are listed in
// order below.

float NovicePilotsAid::ms_fDeadZoneLat = 0.2f;  // 0x00B90C74
float NovicePilotsAid::ms_fLiveZoneLat = 0.5f;  // 0x00B90D34
float NovicePilotsAid::ms_fLiveZoneLatMax = 40.0f;  // 0x00B90DA0
float NovicePilotsAid::ms_fDeadZoneVert = 0.1f;  // 0x00B90DA4
float NovicePilotsAid::ms_fLiveZoneVert = 0.4f;  // 0x00B90DA8
float NovicePilotsAid::ms_fLiveZoneVertMax = 3.0f;  // 0x00B90DAC
float NovicePilotsAid::ms_fFlightBoundsMaxDelta = 0.02f;  // 0x00B90DB0
float NovicePilotsAid::ms_fInputMaxIncDelta = 0.05f;  // 0x00B90DB4
float NovicePilotsAid::ms_fInputMaxDecDelta = 0.1f;  // 0x00B90DB8
float NovicePilotsAid::ms_fTurnScaleLatMin = 0.5f;  // 0x00B90DBC
float NovicePilotsAid::ms_fTurnScaleLatMax = 1.5f;  // 0x00B90DC0
float NovicePilotsAid::ms_fTurnScaleVertMin = 1.0f;  // 0x00B90DC4
float NovicePilotsAid::ms_fTurnScaleVertMax = 2.5f;  // 0x00B90DC8
float NovicePilotsAid::ms_fSmallControlThresh = 0.15f;  // 0x00B90DCC
unsigned int NovicePilotsAid::ms_bSquaredInputScaling = 1;  // 0x00B90DD0
float NovicePilotsAid::ms_fMaxSlowdownAccel = 3.0f;  // 0x00B90DD4
float NovicePilotsAid::ms_fAidForMaxSlowdown = 3.0f;  // 0x00B90DD8
float NovicePilotsAid::ms_fSpeedLossShape = 2.0f;  // 0x00B90DDC
float NovicePilotsAid::ms_fDriftAbortAlignment = 0.5f;  // 0x00B90DE0
float NovicePilotsAid::ms_fDriftAbortMinDistScale = 0.5f;  // 0x00B90DE4
float NovicePilotsAid::ms_fDriftAbortMaxDistScale = 1.5f;  // 0x00B90DE8
float NovicePilotsAid::ms_fDistanceBetweenMarkers = 7.5f;  // 0x00B90DEC
float NovicePilotsAid::ms_fDebugTriLength = 3.0f;  // 0x00B90DF0
float NovicePilotsAid::ms_fDebugTriWidth = 1.25f;  // 0x00B90DF4
unsigned int NovicePilotsAid::ms_uNumDebugMarkers = 32;  // 0x00B90DF8
unsigned int NovicePilotsAid::ms_bForceEnable;  // 0x00C4C760
unsigned int NovicePilotsAid::ms_bForceEnableLine;  // 0x00C4C764
unsigned int NovicePilotsAid::ms_bMovingMarkers;  // 0x00C4C768
unsigned int NovicePilotsAid::ms_bDrawDebugTris;  // 0x00C4C76C

// The debug line: a triangle for each marker, pointing along the up axis of the segment's first waypoint, drawn by a
// debug drawer the game never creates.

SlCoreDebugRenderer* SlCoreDebugRenderer::ms_renderer;  // 0x00E9A990

unsigned int g_NovicePilotsAid_useRouteMarkers;  // 0x00C4C814  Guessed: the name.

// How far along the segment `direction` (from `start`, normalised in place; `length` its length)
// `point` lies: `along` is the projection, kept negative behind the start and 0 past
// the end.
void NovicePilotsAid::CalculateDistanceThroughSegment(SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& start,
	SlSimdMath::SlVector4& along, float& length)
{
	using namespace SlSimdMath;
	const SlVec segment(direction);
	const SlVec scale = SplatX(InvLength(Dot3(segment, segment)));
	length = (Dot3(segment, segment) * scale).X();
	(segment * scale).Store(direction);
	const SlVec offset = SlVec(point) - SlVec(start);
	(SplatX(Dot3(SlVec(direction), offset)) * SlVec(direction)).Store(along);
	m_segmentDistance = Sqrt(Dot3(SlVec(along), SlVec(along))).X();
	if (Dot3(SlVec(direction), offset).X() < 0.0f)
	{
		m_segmentDistance = m_segmentDistance * -1.0f;
	}
	if (m_segmentDistance > length)
	{
		m_segmentDistance = 0.0f;
	}
}

// The point on the segment closest to `point`, the way from `start` to it and from it to `point`,
// and how far along the segment it lies as a fraction (0 .. 1).
void NovicePilotsAid::CalculateClosestPos(SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& point,
	SlSimdMath::SlVector4& start, SlSimdMath::SlVector4& closest,
	SlSimdMath::SlVector4& fromStart, SlSimdMath::SlVector4& toPoint,
	float& fraction)
{
	using namespace SlSimdMath;
	float length;
	SlVector4 along;
	CalculateDistanceThroughSegment(direction, point, start, along, length);
	const SlVec position = SlVec(start) + SlVec(along);
	position.Store(closest);
	(SlVec(point) - position).Store(toPoint);
	const SlVec offset = SlVec(closest) - SlVec(start);
	offset.Store(fromStart);
	float result = fabsf(Dot3(offset, SlVec(direction)).X());
	if (length > 0.0f)
	{
		result /= length;
		if (result < 0.0f)
		{
			result = 0.0f;
		}
		else if (result > 1.0f)
		{
			result = 1.0f;
		}
	}
	else
	{
		result = 0.0f;
	}
	fraction = result;
}

void NovicePilotsAid::UpdateFlightDimension(float& size, float& wanted)
{
	const float delta = wanted - size;
	// (the setting is the original's step at each of 60 updates a second: a speed)
	const float step = ms_fFlightBoundsMaxDelta * kStepsPerSecond * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (size == kUnsetSize || fabsf(delta) < step)
	{
		size = wanted;
		return;
	}
	size += step * (delta < 0.0f ? -1.0f : 1.0f);
}

// The debug display's markers: the route's waypoints from the racer's segment on.
void NovicePilotsAid::GenerateWaypointMarkers(SlSimdMath::SlVector4* positions, unsigned int* indices, unsigned int count)
{
	const unsigned int first = m_pRacer->m_lineTracker.m_location.m_segment;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int segment = (first + i) % static_cast<unsigned int>(m_pRoute->m_count);  // not in the original: the wrap
		positions[i] = m_pRoute->m_pSegments[segment].m_pLink->m_pFrom->m_position;
		indices[i] = segment;
	}
}

void NovicePilotsAid::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "NovicePilotsAid", flags, 1);
	SlXML::AccessGap(group, "NovicePilotsAid", flags);
	SlXML::AccessBool(group, "Force_Enable", &NovicePilotsAid::ms_bForceEnable, flags);
	SlXML::AccessBool(group, "Force_Enable_Line", &NovicePilotsAid::ms_bForceEnableLine, flags);
	SlXML::AccessGap(group, "NovicePilotsAid_ZoneSize", flags);
	SlXML::AccessF32(group, "Dead_Zone_Lat", &NovicePilotsAid::ms_fDeadZoneLat, flags, 0.0f, 0.5f, 0.01f);
	SlXML::AccessF32(group, "Live_Zone_Lat", &NovicePilotsAid::ms_fLiveZoneLat, flags, 0.05f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Live_Zone_Lat_Max", &NovicePilotsAid::ms_fLiveZoneLatMax, flags, 1.0f, 40.0f, 0.25f);
	SlXML::AccessF32(group, "Dead_Zone_Vert", &NovicePilotsAid::ms_fDeadZoneVert, flags, 0.0f, 0.5f, 0.01f);
	SlXML::AccessF32(group, "Live_Zone_Vert", &NovicePilotsAid::ms_fLiveZoneVert, flags, 0.05f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Live_Zone_Vert_Max", &NovicePilotsAid::ms_fLiveZoneVertMax, flags, 1.0f, 40.0f, 0.25f);
	SlXML::AccessF32(group, "Flight_Bounds_Max_Delta", &NovicePilotsAid::ms_fFlightBoundsMaxDelta, flags, 0.0f, 0.5f, 0.01f);
	SlXML::AccessGap(group, "NovicePilotsAid_Correction", flags);
	SlXML::AccessF32(group, "Turn_Scale_Lat_Min", &NovicePilotsAid::ms_fTurnScaleLatMin, flags, 0.25f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Turn_Scale_Lat_Max", &NovicePilotsAid::ms_fTurnScaleLatMax, flags, 0.25f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Turn_Scale_Vert_Min", &NovicePilotsAid::ms_fTurnScaleVertMin, flags, 0.25f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Turn_Scale_Vert_Max", &NovicePilotsAid::ms_fTurnScaleVertMax, flags, 0.25f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Input_Inc_Delta", &NovicePilotsAid::ms_fInputMaxIncDelta, flags, 0.01f, 0.25f, 0.01f);
	SlXML::AccessF32(group, "Max_Input_Dec_Delta", &NovicePilotsAid::ms_fInputMaxDecDelta, flags, 0.01f, 0.25f, 0.01f);
	SlXML::AccessF32(group, "Small_Control_Thresh", &NovicePilotsAid::ms_fSmallControlThresh, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "Squared_Input_Scaling", &NovicePilotsAid::ms_bSquaredInputScaling, flags);
	SlXML::AccessGap(group, "NovicePilotsAid_Slowdown", flags);
	SlXML::AccessF32(group, "Max_Slowdown_Accel", &NovicePilotsAid::ms_fMaxSlowdownAccel, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "Aid_For_Max_Slowdown", &NovicePilotsAid::ms_fAidForMaxSlowdown, flags, 0.0f, 4.0f, 0.1f);
	SlXML::AccessF32(group, "Speed_Loss_Shape", &NovicePilotsAid::ms_fSpeedLossShape, flags, 0.5f, 3.0f, 0.1f);
	SlXML::AccessGap(group, "NovicePilotsAid_DriftAbort", flags);
	SlXML::AccessF32(group, "Drift_Abort_Alignment", &NovicePilotsAid::ms_fDriftAbortAlignment, flags, 0.0f, 1.0f, 0.05f);
	SlXML::AccessF32(group, "Drift_Abort_Min_Dist_Scale", &NovicePilotsAid::ms_fDriftAbortMinDistScale, flags, 0.25f, 1.0f, 0.05f);
	SlXML::AccessF32(group, "Drift_Abort_Max_Dist_Scale", &NovicePilotsAid::ms_fDriftAbortMaxDistScale, flags, 0.25f, 2.5f, 0.05f);
	SlXML::AccessGap(group, "NovicePilotsAid_Line", flags);
	SlXML::AccessF32(group, "Distance_Between_Markers", &NovicePilotsAid::ms_fDistanceBetweenMarkers, flags, 2.0f, 20.0f, 0.5f);
	SlXML::AccessBool(group, "Moving_Markers", &NovicePilotsAid::ms_bMovingMarkers, flags);
	SlXML::AccessGap(group, "NovicePilotsAid_DebugLine", flags);
	SlXML::AccessBool(group, "Draw_Debug_Line_Instead", &NovicePilotsAid::ms_bDrawDebugTris, flags);
	SlXML::AccessF32(group, "Debug_Marker_Length", &NovicePilotsAid::ms_fDebugTriLength, flags, 0.5f, 7.5f, 0.25f);
	SlXML::AccessF32(group, "Debug_Marker_Width", &NovicePilotsAid::ms_fDebugTriWidth, flags, 0.5f, 5.0f, 0.25f);
	SlXML::AccessU32(group, "Num_Debug_Markers", &NovicePilotsAid::ms_uNumDebugMarkers, flags, 1, 64);
}

NovicePilotsAid::~NovicePilotsAid()
{
	GameEffectAnimation** effect = m_pMarkers;
	int count = kMarkerCount;
	do
	{
		if (*effect != 0)
		{
			RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(*effect);
		}
		++effect;
	} while (--count != 0);
}

// The point to steer at: as far down the route as the plane covers in the steer target time
// (15 to 70 m), from `from` towards `to` and on through the following segments' start waypoints
// (the route wraps round); `point` is that point and `offset` the way to it from `origin`.
void NovicePilotsAid::CalculateSteeringPoint(SlSimdMath::SlVector4& origin, SlSimdMath::SlVector4& from, SlSimdMath::SlVector4& to,
	unsigned int segment, SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& offset)
{
	static float s_fSteerTargetTime = 2.0f;  // 0x00B90E38
	const SlSimdMath::SlVec velocity(m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_velocity.m_linear);
	float lookAhead = s_fSteerTargetTime * SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
	if (15.0 > lookAhead)
	{
		lookAhead = 15.0f;
	}
	else if (70.0 < lookAhead)
	{
		lookAhead = 70.0f;
	}
	SlSimdMath::SlVec end(to);
	SlSimdMath::SlVec delta = end - SlSimdMath::SlVec(from);
	SlSimdMath::SlVec scale = SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::Dot3(delta, delta)));
	SlSimdMath::SlVec direction = scale * delta;
	float distance = (SlSimdMath::Dot3(delta, delta) * scale).X();
	while (distance < lookAhead)
	{
		if (++segment == m_pRoute->m_count)
		{
			segment = 0;
		}
		const SlSimdMath::SlVec previous = end;
		end = SlSimdMath::SlVec(m_pRoute->m_pSegments[segment].m_pLink->m_pFrom->m_position);
		delta = end - previous;
		scale = SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::Dot3(delta, delta)));
		direction = scale * delta;
		distance += (SlSimdMath::Dot3(delta, delta) * scale).X();
	}
	const SlSimdMath::SlVec at = end - SlSimdMath::SlVec::Splat(distance - lookAhead) * direction;
	at.Store(point);
	(at - SlSimdMath::SlVec(origin)).Store(offset);
}

void NovicePilotsAid::CalculateFlightPathSize(float lateral, float* vertical)
{
	UpdateFlightDimension(m_latSize, lateral);
	UpdateFlightDimension(m_upSize, vertical[0]);
	UpdateFlightDimension(m_downSize, vertical[1]);
}

void NovicePilotsAid::CalculateAid(SlSimdMath::SlVector4& driftTarget, SlSimdMath::SlVector4& target, float lateral, float vertical)
{
	// sideways
	const float halfLat = ms_fLiveZoneLatMax * 0.5f;
	const float deadLat = m_latSize * ms_fDeadZoneLat;
	const float deadZone = deadLat < halfLat ? deadLat : halfLat;
	const float past = lateral - deadZone * (lateral < 0.0f ? -1.0f : 1.0f);
	float lateralAid;
	if (past * lateral < 0.0f)
	{
		lateralAid = 0.0f;
	}
	else
	{
		const float restLat = ms_fLiveZoneLatMax - deadZone;
		const float liveLat = m_latSize * ms_fLiveZoneLat;
		const float live = liveLat < restLat ? liveLat : restLat;
		lateralAid = -past / live;
		if (lateralAid < -1.0f)
		{
			lateralAid = -1.0f;
		}
		else if (lateralAid > 1.0f)
		{
			lateralAid = 1.0f;
		}
	}
	// vertically
	const float size = vertical > 0.0f ? m_upSize : m_downSize;
	const float halfVert = ms_fLiveZoneVertMax * 0.5f;
	const float deadVert = size * ms_fDeadZoneVert;
	const float deadZoneV = deadVert < halfVert ? deadVert : halfVert;
	const float pastV = vertical - deadZoneV;
	float verticalAid;
	if (pastV * vertical < 0.0f)
	{
		verticalAid = 0.0f;
	}
	else
	{
		const float restVert = ms_fLiveZoneVertMax - deadZoneV;
		const float liveVert = fabsf(size) * ms_fLiveZoneVert;
		const float live = liveVert < restVert ? liveVert : restVert;
		verticalAid = -pastV / live;
		if (verticalAid < -1.0f)
		{
			verticalAid = -1.0f;
		}
		else if (verticalAid > 1.0f)
		{
			verticalAid = 1.0f;
		}
	}
	m_latWeight = fabsf(lateralAid);
	m_vertWeight = fabsf(verticalAid);
	if (ms_bSquaredInputScaling != 0)
	{
		m_latWeight = m_latWeight * m_latWeight;
		m_vertWeight = m_vertWeight * m_vertWeight;
	}
	m_latWeight = 1.0f - m_latWeight;
	m_vertWeight = 1.0f - m_vertWeight;
	float steerGain = (1.0f - m_latWeight) * ms_fTurnScaleLatMax + ms_fTurnScaleLatMin * m_latWeight;
	const float pitchGain = ms_fTurnScaleVertMax * (1.0f - m_vertWeight) + m_vertWeight * ms_fTurnScaleVertMin;
	Racer* const racer = m_pRacer;
	float steer;
	if (racer->IsDrifting() == 0)
	{
		racer->TurnToTargetPoint(target, steer, 0, 1);
	}
	else
	{
		steer = BehaviourAIPlaneTrack::UpdateSteeringDrift(racer, driftTarget, 0, 0, 0);
		steerGain = 1.0f;
	}
	float pitch;
	(m_pRacer)->TurnToTargetPoint(target, pitch, 1, 1);
	float wantedSteer = steer * steerGain;
	if (wantedSteer < -1.0)
	{
		wantedSteer = -1.0f;
	}
	else if (wantedSteer > 1.0f)
	{
		wantedSteer = 1.0f;
	}
	float wantedPitch = pitch * pitchGain;
	if (wantedPitch < -1.0)
	{
		wantedPitch = -1.0f;
	}
	else if (wantedPitch > 1.0f)
	{
		wantedPitch = 1.0f;
	}
	// each input moves towards the wanted one by at most the step (the smaller step when growing; the settings are the
	// original's steps at each of 60 updates a second: speeds)
	const float steps = kStepsPerSecond * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const float steerDelta = wantedSteer - m_steer;
	const float steerStep = (fabsf(wantedSteer) > fabsf(m_steer) ? ms_fInputMaxIncDelta : ms_fInputMaxDecDelta) * steps;
	if (steerStep < fabsf(steerDelta))
	{
		const float sign = steerDelta < 0.0f ? -1.0f : 1.0f;
		m_steer = steerStep * sign + m_steer;
	}
	else
	{
		m_steer = wantedSteer;
	}
	const float pitchDelta = wantedPitch - m_pitch;
	const float pitchStep = (fabsf(wantedPitch) > fabsf(m_pitch) ? ms_fInputMaxIncDelta : ms_fInputMaxDecDelta) * steps;
	if (pitchStep < fabsf(pitchDelta))
	{
		const float sign = pitchDelta < 0.0f ? -1.0f : 1.0f;
		m_pitch = pitchStep * sign + m_pitch;
	}
	else
	{
		m_pitch = wantedPitch;
	}
}

// ApplyAid hands the racer the aid's pitch and roll corrections and scales the player's pitch and roll
// input by how much the aid is steering: a correction above 0.15 leaves the input to the aid's weight (eased towards the input
// by the rest); input against the correction (the pitch flipped unless the racer's control inversion is negative) takes full
// control back. ApplySlowdown brakes the plane along its forward axis by 3 times its mass times the correction strength
// (corrections and lost control squared over 3, at most 1) raised to a tuned value.
void NovicePilotsAid::ApplyAid(float pitch, float roll, float& pitchInput, float& rollInput)
{
	Racer* const racer = m_pRacer;
	const float aidPitch = m_steer;
	const float aidRoll = m_pitch;
	racer->m_stickSensitivityX = aidPitch;
	racer->m_stickSensitivityY = aidRoll;
	float pitchShare = fabsf(aidPitch) / ms_fSmallControlThresh;
	if (1.0f < pitchShare)
	{
		pitchShare = 1.0f;
	}
	float rollShare = fabsf(aidRoll) / ms_fSmallControlThresh;
	if (!(1.0f > rollShare))
	{
		rollShare = 1.0f;
	}
	// (the original kept these shares an update as the weights eased to 1, here as rates a second)
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	pitchShare = SeTickRate::Kept(SeTickRate::RateOfShare(1.0f - pitchShare), dt);
	rollShare = SeTickRate::Kept(SeTickRate::RateOfShare(1.0f - rollShare), dt);
	m_latWeight = pitchShare * m_latWeight + (1.0f - pitchShare);
	m_vertWeight = rollShare * m_vertWeight + (1.0f - rollShare);
	float input = pitchInput;
	if (-1 < racer->m_controlFlip)
	{
		input = -input;
	}
	if (input * pitch < 0.0f)
	{
		m_latWeight = 1.0f;
	}
	if (rollInput* roll < 0.0f)
	{
		m_vertWeight = 1.0f;
	}
	pitchInput = m_latWeight * pitchInput;
	rollInput = m_vertWeight * rollInput;
}

void NovicePilotsAid::ApplySlowdown()
{
	SlBody* const body = m_pRacer->m_models[eVehicleType_Plane].m_pBody;
	const float pitchLost = 1.0f - m_latWeight;
	const float rollLost = 1.0f - m_vertWeight;
	const float aidPitch = m_steer;
	const float aidRoll = m_pitch;
	float strength = (aidRoll * aidRoll + aidPitch * aidPitch + pitchLost * pitchLost + rollLost * rollLost) / ms_fAidForMaxSlowdown;
	strength = 1.0f > strength ? strength : 1.0f;
	const float scale = -powf(strength, ms_fSpeedLossShape) * ms_fMaxSlowdownAccel * body->m_mass;
	const SlSimdMath::SlVector4& forward = body->m_shapeTransform.row[2];
	SlSimdMath::SlVector4 force;
	(SlSimdMath::SlVec::Splat(scale) * SlSimdMath::SlVec(forward)).Store(force);
	body->AddWorldForce(force);
}

void NovicePilotsAid::GenerateEvenlySpacedMarkers(SlSimdMath::SlVector4* positions, unsigned int* indices, unsigned int count)
{
	using namespace SlSimdMath;
	unsigned int segment = m_pRacer->m_lineTracker.m_location.m_segment;
	unsigned int next = segment + 1;
	if (next == m_pRoute->m_count)
	{
		next = 0;
	}
	if (m_pRacer->ForcesNoviceMarkers() == 0 && (m_requested != 0 || ms_bForceEnableLine != 0))
	{
		const ::User* const user = m_pRacer->m_pUser;
		if ((user == 0 || user->m_controlOptions.m_flightAssist == 0) && ms_bForceEnable == 0)
		{
			const Siff::NavData::NavRacingLineSeg* const segments = m_pRoute->m_pSegments;
			SlVector4 start;
			SlVector4 direction;
			SlVector4 position;
			SlVector4 along;
			float length;
			start = segments[segment].m_position;
			(SlVec(segments[next].m_position) - SlVec(segments[segment].m_position)).Store(direction);
			position = m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3];
			CalculateDistanceThroughSegment(direction, position, start, along, length);
		}
	}
	if (segment == static_cast<unsigned int>(m_nextMarkerSegment))
	{
		m_markerPhase = m_nextMarkerPhase;
	}
	float offset = m_segmentDistance;
	if (ms_bMovingMarkers == 0)
	{
		const float spacing = ms_fDistanceBetweenMarkers;
		offset = spacing * static_cast<int>(m_segmentDistance / spacing) + m_markerPhase;
	}
	float target = offset;
	float place = offset;
	float total = 0.0f;
	unsigned int marker = 0;
	bool more = true;
	do
	{
		const Siff::NavData::NavRacingLineSeg* const segments = m_pRoute->m_pSegments;
		const SlVec from(segments[segment].m_position);
		if (++segment == m_pRoute->m_count)
		{
			segment = 0;
		}
		const SlVec delta = SlVec(segments[segment].m_position) - from;
		const SlVec scale = SplatX(InvLength(Dot3(delta, delta)));
		const SlVec direction = scale * delta;
		const float length = (Dot3(delta, delta) * scale).X();
		total += length;
		while (target < total)
		{
			if (marker >= count)
			{
				break;
			}
			SetW(SlVec::Splat(place) * direction + from, SlVec(cOne)).Store(positions[marker]);
			indices[marker] = segment == 0 ? m_pRoute->m_count - 1 : segment - 1;
			if (++marker == count)
			{
				more = false;
			}
			target += ms_fDistanceBetweenMarkers;
			place += ms_fDistanceBetweenMarkers;
		}
		place -= length;
		if (segment == next)
		{
			m_nextMarkerSegment = segment;
			m_nextMarkerPhase = place;
		}
	} while (more);
}

void NovicePilotsAid::GenerateTriangle(const SlSimdMath::SlVector4& position, unsigned int segment, unsigned int vertex,
	SlSimdMath::SlVector4* vertices, unsigned int* colours, unsigned int colour, float length, float width)
{
	using SlSimdMath::SlVec;
	const Siff::NavData::NavWaypoint* const waypoint = m_pRoute->m_pSegments[segment].m_pLink->m_pFrom;
	const SlVec up(waypoint->m_up);
	const SlVec across = SlSimdMath::Cross3(up, SlVec(waypoint->m_side));
	const float left = width * 0.5f;
	const float right = width * -0.5f;
	(SlVec::Splat(length) * up + SlVec(position)).Store(vertices[vertex]);
	(SlVec::Splat(left) * across + SlVec(position)).Store(vertices[vertex + 1]);
	(SlVec::Splat(right) * across + SlVec(position)).Store(vertices[vertex + 2]);
	colours[vertex] = colour;
	colours[vertex + 1] = colour;
	colours[vertex + 2] = colour;
}

void NovicePilotsAid::DisableMarkers()
{
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		const GameEffectAnimation* const effect = m_pMarkers[i];
		SeInstanceTransformNode* const node = effect == 0 ? 0 : effect->m_pRoot.Get();
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

void NovicePilotsAid::RenderDebug()
{
	if (ms_bDrawDebugTris == 0)
	{
		return;
	}
	if (m_pRacer->ForcesNoviceMarkers() == 0)
	{
		const ::User* const user = m_pRacer->m_pUser;
		if (((user == 0 || user->m_controlOptions.m_flightAssist == 0 || GameManager::m_GameConfig.m_difficulty > 1) &&
			ms_bForceEnable == 0 && m_requested == 0 && ms_bForceEnableLine == 0) ||
			m_pRacer == 0 || m_pRoute == 0)
		{
			return;
		}
	}
	if (m_pRacer->m_driveMode != eDriveMode_Plane)
	{
		return;
	}
	const unsigned int count = ms_uNumDebugMarkers;
	unsigned int* const colours = static_cast<unsigned int*>(_alloca(count * 3 * sizeof(unsigned int)));
	SlSimdMath::SlVector4* const vertices = reinterpret_cast<SlSimdMath::SlVector4*>(
		(reinterpret_cast<size_t>(_alloca(count * 3 * 0x10 + 0x10)) + 0xF) & ~static_cast<size_t>(0xF));
	SlSimdMath::SlVector4* const positions = reinterpret_cast<SlSimdMath::SlVector4*>(
		(reinterpret_cast<size_t>(_alloca((count + 1) * 0x10)) + 0xF) & ~static_cast<size_t>(0xF));
	unsigned int* const indices = reinterpret_cast<unsigned int*>(
		(reinterpret_cast<size_t>(_alloca(count * 4 + 0x10)) + 0xF) & ~static_cast<size_t>(0xF));
	if (g_NovicePilotsAid_useRouteMarkers != 0)
	{
		GenerateWaypointMarkers(positions, indices, count);
	}
	else
	{
		GenerateEvenlySpacedMarkers(positions, indices, count);
	}
	for (unsigned int i = 0; i < ms_uNumDebugMarkers; ++i)
	{
		GenerateTriangle(positions[i], indices[i], i * 3, vertices, colours, SlColourStatic<SlColourRGBA>::GREEN.m_packed,
			ms_fDebugTriLength, ms_fDebugTriWidth);
	}
	if (SlCoreDebugRenderer::ms_renderer != 0)
	{
		SlCoreDebugRenderer::ms_renderer->DrawTriangles(vertices, colours, ms_uNumDebugMarkers * 3);
	}
}

void NovicePilotsAid::Reset()
{
	m_pRoute = 0;
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		racer->m_lineTracker.SetFixedRacingLine(0, 0xFFFFFFFF, 0);
	}
	m_steer = 0.0f;
	m_nextMarkerSegment = 0;
	m_pitch = 0.0f;
	m_latWeight = 0.0f;
	m_vertWeight = 0.0f;
	m_segmentDistance = 0.0f;
	m_markerPhase = 0.0f;
	m_nextMarkerPhase = 0.0f;
	m_latSize = kUnsetSize;
	m_downSize = kUnsetSize;
	m_upSize = kUnsetSize;
	DisableMarkers();
}

void NovicePilotsAid::UpdateEffects(GameEffectAnimation* effect, const SlSimdMath::SlVector4& position, unsigned int index)
{
	const Siff::NavData::NavWaypoint* const waypoint = m_pRoute->m_pSegments[index].m_pLink->m_pFrom;
	const SlSimdMath::SlVec forward(waypoint->m_side);
	const SlSimdMath::SlVec up(waypoint->m_up);
	const SlSimdMath::SlVec at(position);
	SeInstanceTransformNode* const node = effect->m_pRoot;
	SlSimdMath::SlMatrix4& m = node->m_local;
	if (ms_bMovingMarkers == 0 && memcmp(&m.row[3], &position, 3 * sizeof(float)) != 0)
	{
		// uncapped (not in the original game): the markers stand still along the line, and when the racer passes one each
		// takes the next one's place, 7.5 m on: drawn there at once, or the blend slides the whole line forward
		SeWindowManager_SnapTree(node);
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::Cross3(up, forward).Store(m.row[0]);
	forward.Store(m.row[1]);
	up.Store(m.row[2]);
	at.Store(m.row[3]);
	SeInstanceTransformNode* const shown = effect->m_pRoot;
	shown->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender, 0);
}

NovicePilotsAid::NovicePilotsAid() : m_pRacer(0), m_requested(0)
{
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		m_pMarkers[i] = 0;
	}
	Reset();
}

void NovicePilotsAid::UpdateMarkers()
{
	if (m_pRacer->ForcesNoviceMarkers() != 0 ||
		(m_pRacer->m_pUser != 0 && m_pRacer->m_pUser->m_controlOptions.m_flightAssist != 0 && GameManager::m_GameConfig.m_difficulty <= 1) ||
		ms_bForceEnable != 0 || m_requested != 0 || ms_bForceEnableLine != 0)
	{
		const Racer* const owner = m_pRacer;
		if (owner != 0 && m_pRoute != 0 && ms_bDrawDebugTris == 0 && owner->m_driveMode == eDriveMode_Plane)
		{
			// both scratch arrays on the stack, 16-aligned by hand
			SlSimdMath::SlVector4* const positions = reinterpret_cast<SlSimdMath::SlVector4*>(
				(reinterpret_cast<size_t>(_alloca(kNumMarkers * sizeof(SlSimdMath::SlVector4) + 16)) + 15) & ~static_cast<size_t>(15));
			unsigned int* const indices = reinterpret_cast<unsigned int*>(
				(reinterpret_cast<size_t>(_alloca(kNumMarkers * sizeof(unsigned int) + 16)) + 15) & ~static_cast<size_t>(15));
			GenerateEvenlySpacedMarkers(positions, indices, kNumMarkers);
			for (unsigned int i = 0; i < kNumMarkers; ++i)
			{
				UpdateEffects(m_pMarkers[i], positions[i], indices[i]);
			}
			return;
		}
	}
	DisableMarkers();
}

void NovicePilotsAid::Init(Racer* racer)
{
	if (m_pRacer != racer)
	{
		m_pRacer = racer;
	}
	GameEffectAnimation** slot = m_pMarkers;
	for (int count = kMarkerCount; count != 0; --count, ++slot)
	{
		if (*slot != 0)
		{
			continue;
		}
		GameEffectAnimation* const marker = new (16) GameEffectAnimation();
		if (marker != 0)
		{
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(marker);
			{
				const SePtr<SeNodeBase> root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
				marker->Instance(SlStringIdHash<90>::Calc("assets/default/track_furniture/scenes/flightmarker_entity.mb:se_entity_flightmarker.model", kFnvOffsetBasis),
					static_cast<SeGraphNode*>(root.Get()));
			}
			marker->m_options = GameEffectAnimation::kOption_KeepAlive;
		}
		*slot = marker;
		if (marker != 0)
		{
			const unsigned int mask = m_pRacer->m_renderMask;
			marker->m_pRoot->ModifyRenderMask(mask, ~mask & SlSceneLayer_Views, 1);
		}
	}
}

void NovicePilotsAid::Update(float& pitchInput, float& rollInput)
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_pRacer->GetDriveMode(1) != eDriveMode_Plane)
	{
		Reset();
		return;
	}
	if (m_pRoute != 0 && (m_pRoute->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Disabled) != 0)
	{
		m_pRoute = 0;
		m_pRacer->m_lineTracker.SetFixedRacingLine(0, 0xFFFFFFFF, 0);
		return;
	}
	NavRacingLineTracker* const tracker = &m_pRacer->m_lineTracker;
	if (tracker == 0)
	{
		return;
	}
	if (m_pRoute == 0)
	{
		m_pRoute = tracker->m_location.m_pLine;
	}
	const ::User* const user = m_pRacer->m_pUser;
	const bool aiding = m_pRacer->ForcesNoviceMarkers() != 0
		|| (user != 0 && user->m_controlOptions.m_flightAssist != 0 && GameManager::m_GameConfig.m_difficulty <= 1)
		|| ms_bForceEnable != 0;
	if (aiding)
	{
		m_pRacer->m_lineTracker.SetFixedRacingLine(m_pRoute, 0xFFFFFFFF, 0);
		const unsigned int segment = m_pRacer->m_lineTracker.m_location.m_segment;
		unsigned int next = segment + 1;
		if (next >= m_pRoute->m_count)
		{
			next -= m_pRoute->m_count;
		}
		Siff::NavData::NavWaypoint* const from = m_pRoute->m_pSegments[segment].m_pLink->m_pFrom;
		Siff::NavData::NavWaypoint* const to = m_pRoute->m_pSegments[next].m_pLink->m_pFrom;
		const SlMatrix4& body = m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform;
		const SlVec fromPosition(from->m_position);
		const SlVec toPosition(to->m_position);
		SlVector4 direction;
		(toPosition - fromPosition).Store(direction);
		SlVector4 forward;
		forward = body.row[2];
		SlVector4 position;
		position = body.row[3];
		SlVector4 closest;
		SlVector4 sideLocal;
		SlVector4 toPilot;
		float fraction;
		CalculateClosestPos(direction, position, from->m_position, closest, sideLocal, toPilot, fraction);
		const SlVec fromSide(from->m_side);
		const SlVec side = (SlVec(to->m_side) - fromSide) * SlVec::Splat(fraction) + fromSide;
		const SlVec up = Cross3(side, SlVec(direction));
		SlVector4 steerPoint;
		SlVector4 steerOffset;
		CalculateSteeringPoint(position, closest, to->m_position, next, steerPoint, steerOffset);
		const float alignment = Dot3(up, SlVec(forward)).X();
		const float above = Dot3(SlVec(toPilot), up).X();
		const float beside = Dot3(SlVec(toPilot), side).X();
		const float upSign = above * Dot3(SlVec(forward), SlVec(direction)).X() < 0.0f ? -1.0f : 1.0f;
		const float sideSign = beside < 0.0f ? -1.0f : 1.0f;
		const SlVec aboveVector = up * SlVec::Splat(above);
		const SlVec besideVector = side * SlVec::Splat(beside);
		const float pitchError = Sqrt(Dot3(aboveVector, aboveVector)).X() * upSign;
		const float rollError = Sqrt(Dot3(besideVector, besideVector)).X() * sideSign;
		CalculateFlightPathSize(tracker->m_location.GetTrackWidth() * 0.5f, &from->m_heightAbove);
		CalculateAid(steerPoint, steerOffset, pitchError, rollError);
		const bool towards = alignment * upSign > 0.0f;
		const float live = m_latSize * ms_fLiveZoneLat;
		const float liveZone = SlMinFloat(&live, &NovicePilotsAid::ms_fLiveZoneLatMax);
		if (m_pRacer->IsDrifting() != 0 && towards)
		{
			const float distance = fabsf(pitchError);
			if (liveZone * ms_fDriftAbortMinDistScale < distance)
			{
				if (ms_fDriftAbortAlignment < fabsf(alignment))
				{
					m_pRacer->ForceEndDrift();
				}
				else if (liveZone * ms_fDriftAbortMaxDistScale < distance)
				{
					m_pRacer->ForceEndDrift();
				}
			}
		}
		ApplyAid(pitchError, rollError, pitchInput, rollInput);
		ApplySlowdown();
	}
	else if (m_requested == 0 && ms_bForceEnableLine == 0)
	{
		Reset();
		return;
	}
	UpdateMarkers();
}

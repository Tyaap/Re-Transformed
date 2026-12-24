#include "GameCameraComponentElevation.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "CameraApprovalViewerSubject.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

class SlXMLAttribute;

// The saved tuning values of this file's setup classes.
void RuCameraComponentElevationDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "ElevationDef", flags, 0);
	SlXML::AccessBool(group, "CalculateElevationOffset", &m_calculateElevationOffset, flags);
	SlXML::AccessBool(group, "ShowDebugGraph", &m_showDebugGraph, flags);
	SlXML::AccessBool(group, "UseTrackDirection", &m_useTrackDirection, flags);
	SlXML::AccessBool(group, "UseRacerVelocity", &m_useRacerVelocity, flags);
	SlXML::AccessF32(group, "fMinOffset", &m_fMinOffset, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fMaxOffset", &m_fMaxOffset, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessU32(group, "uNumSegments", &m_uNumSegments, flags, 1, 30);
	SlXML::AccessF32(group, "fStepSize", &m_fStepSize, flags, 1.0f, 25.0f, 1.0f);
	SlXML::AccessF32(group, "fStartDist", &m_fStartDist, flags, 0.0f, 50.0f, 1.0f);
}

float RuCameraComponentElevationInstance::CalcOffsetElevation(const RuCameraComponentElevationDef& definition, float elevation)
{
	if (definition.m_calculateElevationOffset != 0)
	{
		const float up = definition.m_fMaxOffset - elevation;
		if (m_elevationOffset < 0.0f)
		{
			float down = elevation - definition.m_fMinOffset;
			down = down * m_elevationOffset;
			return elevation - down;
		}
		const float step = m_elevationOffset * up;
		elevation = elevation - step;
	}
	return elevation;
}

// The offset and the samples and history cleared.
RuCameraComponentElevationInstance::RuCameraComponentElevationInstance()
{
	m_elevationOffset = 0.0f;
	for (int i = 0; i < 32; ++i)
	{
		m_samples[i] = 0.0f;
		m_history[i] = 0.0f;
	}
}

// with the offset on, a racer on a racing line and a subject, the
// reference "up" is the subject's forward, flipped when it points against the current waypoint's up;
// along the track's up (between the link's waypoints) with UseTrackDirection; with UseRacerVelocity
// and the subject moving (above 0.1), the side between the waypoints crossed twice with the
// direction of travel. Each of the segments (from fStartDist, fStepSize apart, flipped with the
// reference) samples the track side there against it (clamped to +-1 in m_samples); their mean
// enters the history (the newest first) and the offset eases a tenth of the way towards the
// history's mean.
void RuCameraComponentElevationInstance::Update(float, Racer* racer, const SlCameraSubject* subject, unsigned int reset,
	const RuCameraComponentElevationDef& definition)
{
	using namespace SlSimdMath;
	const double kTenth = 0.1f;
	if (reset != 0)
	{
		m_elevationOffset = 0.0f;
		for (int i = 0; i < 32; ++i)
		{
			m_samples[i] = 0.0f;
			m_history[i] = 0.0f;
		}
	}
	if (definition.m_calculateElevationOffset == 0 || racer == 0 || subject == 0)
	{
		return;
	}
	NavRacingLineTracker* const tracker = &racer->m_lineTracker;
	if (tracker == 0 || tracker->m_location.m_pLine == 0)
	{
		return;
	}
	SlVector4 reference;
	SlVec(subject->m_transform.row[2]).Store(&reference.X());
	float direction = 1.0f;
	const Siff::NavData::NavRacingLineSeg* const segment = tracker->GetCurrentSeg();
	if (segment != 0)
	{
		SlVector4 facing;
		Dot4(SlVec(segment->m_pLink->m_pFrom->m_up), SlVec(reference)).Store(&facing.X());
		if (facing.X() < 0.0f)
		{
			direction = -1.0f;
		}
	}
	const float along = tracker->m_location.m_along;
	if (definition.m_useTrackDirection != 0 && segment != 0)  // not in the original: the segment's test, here and below
	{
		const Siff::NavData::NavWaypointLink* const link = segment->m_pLink;
		const SlVec from = SlVec(link->m_pFrom->m_up);
		const SlVec up = (SlVec(link->m_pTo->m_up) - from) * SlVec::Splat(along) + from;
		(Normalise4(up) * SlVec::Splat(direction)).Store(&reference.X());
	}
	if (definition.m_useRacerVelocity != 0 && segment != 0)
	{
		const Siff::NavData::NavWaypointLink* const link = segment->m_pLink;
		const SlVec from = SlVec(link->m_pFrom->m_side);
		const SlVec side = Normalise4((SlVec(link->m_pTo->m_side) - from) * SlVec::Splat(along) + from);
		const SlVec velocity = SlVec(subject->m_velocity);
		const SlVec speedSq = Dot4(velocity, velocity);
		const SlVec inverse = InvLengthUnguardedSplat(speedSq);
		const float speed = (speedSq * inverse).X();
		if (kTenth < speed)
		{
			const SlVec heading = inverse * velocity;
			Normalise4(Cross3(side, Cross3(heading, side))).Store(&reference.X());
		}
	}
	float distance = definition.m_fStartDist;
	SlVec total = SlVec(cZero);
	for (unsigned int i = 0; i < definition.m_uNumSegments; ++i)
	{
		NavRacingLineLocation location;
		float unused = 0.0f;  // (unset in the original, and read)
		tracker->GetPointDownRacingLine(distance * direction, &location, &unused, 0, 0);
		SlVector4 trackSide;
		location.GetTrackUp(&trackSide);
		const SlVec slope = Dot4(SlVec(trackSide), SlVec(reference));
		const float value = slope.X();
		float clamped = -1.0f;
		if (!(value < -1.0f))
		{
			clamped = value;
			if (value > 1.0f)
			{
				clamped = 1.0f;
			}
		}
		m_samples[i] = clamped;
		total = total + slope;
		distance = definition.m_fStepSize + distance;
	}
	const SlVec mean = SlVec::Splat(1.0f / static_cast<float>(definition.m_uNumSegments)) * total;
	// the history holds 60 Hz steps (SeTickRate): above 60 Hz a step that does not end a 60 Hz tick only
	// refreshes the newest entry
	if (SeTickRate::IsFirstStepOfTick())
	{
		for (unsigned int i = 0; i < definition.m_uHistoryLength; ++i)
		{
			const unsigned int k = definition.m_uHistoryLength - i;
			m_history[k] = m_history[k - 1];
		}
	}
	m_history[0] = mean.X();
	const unsigned int count = definition.m_uHistoryLength;
	float sum = 0.0f;
	for (unsigned int i = 0; i < count; ++i)
	{
		sum = sum + m_history[i];
	}
	const float average = sum / static_cast<float>(count);
	// a 60 Hz step's blend over the tick's share (SeTickRate)
	const double tenth = static_cast<double>(SeTickRate::Fraction(static_cast<float>(kTenth), SeTickRate::N()));
	m_elevationOffset = static_cast<float>((average - m_elevationOffset) * tenth + m_elevationOffset);
}

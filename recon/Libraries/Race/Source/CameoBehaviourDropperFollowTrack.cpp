// Identifiers that are not from the matched symbols are
// descriptive guesses.
#include "CameoBehaviourDropperFollowTrack.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourDropper.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

CameoBehaviourDropperFollowTrack::CameoBehaviourDropperFollowTrack()
{
}

CameoBehaviourDropperFollowTrack::~CameoBehaviourDropperFollowTrack()
{
}

void CameoBehaviourDropperFollowTrack::OnEnter()
{
	CameoBehaviourDropper::OnEnter();

	m_tracker.Reset();
	m_tracker.m_lookAhead = 2;
	m_tracker.m_targetWaypoint = 0xFFFFFFFF;
	m_tracker.UpdatePosition(m_object->m_world.row[3], 0);
}

void CameoBehaviourDropperFollowTrack::OnUpdate()
{
	m_tracker.UpdatePosition(m_object->m_world.row[3], 0);
	CameoBehaviourDropper::OnUpdate();
}

// Places the object on the track: up vector, side vector and direction all come from the tracker's
// current location.
void CameoBehaviourDropperFollowTrack::UpdateSplinePosition()
{
	CameoBehaviourDropper::UpdateSplinePosition();

	CameoObjectInstanceNode* const sideNode = m_object.Get();     // flagged before the write
	sideNode->SignalDirty();
	sideNode->m_bLocalChanged = 1;
	m_tracker.m_location.GetTrackSide(&sideNode->m_local.row[0]);
	CameoObjectInstanceNode* const upNode = m_object.Get();     // flagged before the write
	upNode->SignalDirty();
	upNode->m_bLocalChanged = 1;
	m_tracker.m_location.GetTrackUp(&upNode->m_local.row[1]);
	CameoObjectInstanceNode* const dirNode = m_object.Get();     // flagged before the write
	dirNode->SignalDirty();
	dirNode->m_bLocalChanged = 1;
	m_tracker.m_location.GetTrackDir(&dirNode->m_local.row[2]);
}

float CameoBehaviourDropperFollowTrack::SetSplinePostion(float splinePosition, unsigned int /*unused*/)
{
	CameoObjectInstanceNode* const node = m_object.Get();
	if (node->m_spline.Get() != 0)
	{
		const SeInstanceSplineNode* const spline = node->m_spline.Get();
		SlVector4 secondResult;     // filled in by GetSplinePos and not used
		// the node is flagged before the spline is evaluated.
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlVector4& destination = node->m_local.row[3];
		destination = spline->GetSplinePos(splinePosition, &secondResult);
	}
	return 1.0f;
}

// An animated hazard: a cameo that moves along a spline and explodes on racers. It idles, plays
// its "ActiveStart" / "ActiveIdle" / "ActiveEnd" time lines as racers come within its radii, and
// after an explosion (state 6) waits for the object's spawn time before it starts over.
#include "CameoBehaviourAnimatedHazard.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Message.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeCore/Common/SeNodeBase.h"

#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlCore/Common/SlColourf.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceEntityNode;

namespace
{
	const float kExplosionLeadSpeed = 10.0f;
	const float kExplosionLeadScale = 0.25f;
}

unsigned int g_IdleHash_2 = Hash("Idle");                                           // 0x00C50DB8 "Idle"
unsigned int g_ActiveStartHash = Hash("ActiveStart");                                      // 0x00C50DBC "ActiveStart"
unsigned int g_ActiveIdleHash_2 = Hash("ActiveIdle");                                     // 0x00C50DC0 "ActiveIdle"
unsigned int g_ActiveEndHash_2 = Hash("ActiveEnd");                                      // 0x00C50DC4 "ActiveEnd"
unsigned int g_CameoBehaviourAnimatedHazard_ExplosionTimeLine = Hash("Hit");              // 0x00C50DC8 "Hit"
unsigned int g_MoveHash_2 = Hash("Move");                                           // 0x00C50DCC "Move"
unsigned int g_ActiveMoveHash_2 = Hash("ActiveMove");                                          // 0x00C50DD0

void CameoBehaviourAnimatedHazard::Reset()
{
	CameoBehaviourBase::Reset();
	m_hazardState = kState_Start;
}

// The hazard's entities take its colour.
void CameoBehaviourAnimatedHazard::UpdateVisibility(SeInstanceEntityNode*, SlColourf<0, 1, 2, 3>& colour)
{
	colour = m_colour;
}

// UpdateFade: the fade timer runs down and the colour moves from its start to its end colour.
void CameoBehaviourAnimatedHazard::UpdateFade()
{
	if (m_fadeTime > 0.0f)
	{
		m_fadeTime -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}
	else
	{
		m_fadeTime = 0.0f;
	}
	if (m_fadeTime >= 0.0f && m_fadeDuration != 0.0f)
	{
		const float amount = 1.0f - m_fadeTime / m_fadeDuration;
		m_colour[3] = (m_fadeTo[3] - m_fadeFrom[3]) * amount + m_fadeFrom[3];
		m_colour[0] = (m_fadeTo[0] - m_fadeFrom[0]) * amount + m_fadeFrom[0];
		m_colour[1] = (m_fadeTo[1] - m_fadeFrom[1]) * amount + m_fadeFrom[1];
		m_colour[2] = (m_fadeTo[2] - m_fadeFrom[2]) * amount + m_fadeFrom[2];
	}
}

// Moving the hazard along its spline: its cameo object takes the position with
// the hazard's arc lengths. Without an object the answer is 1; with one the PC returns whatever
// the object's call left (it returns nothing), here also 1.
float CameoBehaviourAnimatedHazard::SetSplinePostion(float position, unsigned int spline)
{
	CameoObjectInstanceNode* const object = m_object.Get();
	if (object != 0)
	{
		return object->SetSplinePosition(position, spline, &m_arcLengths);
	}
	return 1.0f;
}

void CameoBehaviourAnimatedHazard::OnExit()
{
	CameoBehaviourBase::OnExit();
	m_arcLengths.Clear();
}

// UpdateBlink: a blinking object is shown and hidden in turn, every 0.1 seconds.
void CameoBehaviourAnimatedHazard::UpdateBlink()
{
	if (m_blinking != 0)
	{
		const float elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_showTime;
		m_showTime = elapsed;
		if (elapsed > 0.1f)
		{
			m_showTime = 0.0f;
			m_shown = m_shown == 0;
			if (m_shown != 0)
			{
				ShowNode(SePtr<SeNodeBase>(m_object.Get()));
			}
			else
			{
				HideNode(SePtr<SeNodeBase>(m_object.Get()));
			}
		}
	}
}

CameoBehaviourAnimatedHazard::CameoBehaviourAnimatedHazard()
{
}

CameoBehaviourAnimatedHazard::~CameoBehaviourAnimatedHazard()
{
}

// OnEnter: the base enters, the movement starts over and, with the object's spline, its arc
// lengths are cached and the speed and start position taken, the hazard put at its spline
// position. The frame becomes the identity, the object is shown and the timers cleared.
void CameoBehaviourAnimatedHazard::OnEnter()
{
	CameoBehaviourBase::OnEnter();
	m_splineSpeed = 0.0f;
	m_splineLength = 0.0f;
	m_splinePosition = 0.0f;
	m_hazardState = kState_Start;
	m_extraTime = 0.0f;
	SeInstanceSplineNode* const spline = m_object->m_spline.Get();
	if (spline != 0)
	{
		m_splineLength = spline->CacheArcLengths(m_arcLengths);
		const CameoObjectInstanceNode* const object = m_object.Get();
		m_splineSpeed = object->m_splineSpeed;
		const float start = object->m_splineStartPos;
		m_splinePosition = start;
		SetSplinePostion(start, 1);
	}
	m_timer = 0.0f;
	SlSimdMath::StoreIdentity(m_frame);
	m_blinking = 0;
	ShowNode(SePtr<SeNodeBase>(m_object.Get()));
	m_showTime = 0.0f;
	m_showPending = 0;
	m_blinking = 0;
	m_shown = 1;
}

// TriggerExplosion: when the "Hit" time line does not play and the object fades, the object starts
// blinking once; otherwise the hazard goes to its exploded state (the time left on the spline, for
// an object that moves along one, added to its wait) and every trigger restarts with flags 2 and 4
// cleared.
void CameoBehaviourAnimatedHazard::TriggerExplosion(SlSimdMath::SlMatrix4&)
{
	if (PlayTimeLine(g_CameoBehaviourAnimatedHazard_ExplosionTimeLine, 0, -1.0f) == 0 && m_object->m_pFader != 0)
	{
		if (m_showPending == 0)
		{
			m_showPending = 1;
			m_blinking = 1;
			HideNode(SePtr<SeNodeBase>(m_object.Get()));
			m_showTime = 0.0f;
			m_shown = 0;
		}
		return;
	}
	const CameoObjectInstanceNode* const object = m_object.Get();
	if ((object->m_cameoFlags & 2) != 0 && object->m_spline.Get() != 0 && object->m_splineSpeed != 0.0f)
	{
		m_extraTime = (m_splineLength - m_splinePosition * m_splineLength) / object->m_splineSpeed;
	}
	m_timer = 0.0f;
	m_hazardState = kState_Exploded;
	for (unsigned int i = 0; i < m_triggers.GetSize(); ++i)
	{
		SeGraphNode* const model = m_triggers[i];
		model->OnReset();
		model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	}
}

// UpdateSplinePosition: the hazard advances along its spline at its speed - or, for an object that
// follows the race leader (flag 8), at that racer's speed, no slower than the object's minimum. At
// the end of an open spline an object with flag 1 explodes and starts over.
void CameoBehaviourAnimatedHazard::UpdateSplinePosition()
{
	const CameoObjectInstanceNode* const object = m_object.Get();
	const unsigned int flags = object->m_cameoFlags;
	if ((flags & 0x20) != 0 || object->m_spline.Get() == 0)
	{
		return;
	}
	float speed = m_splineSpeed;
	if ((flags & 8) != 0)
	{
		const int leader = RaceHandler::m_pRacePositions[0].m_racer;
		if (leader >= 0)
		{
			Racer* const racer = RaceHandler::GetCar(leader);
			if (racer != 0)
			{
				const double minimum = object->m_minSplineSpeed;
				if (racer->GetVehicleSpeedMps() < minimum)
				{
					speed = m_object->m_minSplineSpeed;
				}
				else
				{
					speed = racer->GetVehicleSpeedMps();
				}
			}
		}
	}
	if (speed > 1.1920929e-07f)
	{
		const float position = m_object->m_spline->CatmullRomSplineParameterFromArcLength(
			m_splinePosition, speed * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime, m_arcLengths);
		m_splinePosition = position;
		SetSplinePostion(position, 1);
		if (m_splinePosition >= 1.0f && (m_object->m_spline->m_splineFlags & 1) == 0 && (m_object->m_cameoFlags & 1) != 0)
		{
			SlSimdMath::SlMatrix4R transform(SlSimdMath::SlMatrix4R::At(&m_object->m_local));
			TriggerExplosion(transform.AsMatrix4());
			m_splinePosition = 0.0f;
		}
	}
}

// TriggerExplosionWithRacer: a racer going faster than 10 m/s moves the explosion ahead of
// itself, a quarter of its speed along its direction of travel.
void CameoBehaviourAnimatedHazard::TriggerExplosionWithRacer(Racer* racer, SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	if (racer != 0)
	{
		const SlVector4 position = racer->GetPhysPosition();
		SlVector4 velocity = racer->GetLinVelocity();
		float lead = racer->GetVehicleSpeedMps();
		if (lead > kExplosionLeadSpeed)
		{
			lead = lead * kExplosionLeadScale;
			velocity = Normalise3(SlSimdMath::SlVec(velocity));
			(SlVec(position) + SlVec::Splat(lead) * SlVec(velocity)).Store(transform.row[3]);
		}
	}
	TriggerExplosion(transform);
}

// CheckForCollisionWithRacer: the first collision phantom that a racer is inside (or any when
// forced) sets the hazard off - with that racer (or the one given), who may earn the "Zui Quan"
// sticker in an online game of mode 1, or on its own when nobody is inside. Untouched phantoms let
// a blinking object show again. Returns the racer hit.
Racer* CameoBehaviourAnimatedHazard::CheckForCollisionWithRacer(int force, Racer* racer)
{
	SlSimdMath::SlMatrix4 transform;
	SlSimdMath::CopyMatrix(transform, m_object->m_world);
	for (unsigned int i = 0; i < m_phantoms.GetSize(); ++i)
	{
		const TriggerPhantomInstanceNode* const phantom = i < m_phantoms.GetSize() ? m_phantoms[i] : 0;
		if (phantom->m_racerHitMask != 0 || force != 0)
		{
			const int index = TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(phantom);
			if (index == -1)
			{
				if (racer == 0)
				{
					TriggerExplosion(transform);
					return 0;
				}
			}
			else if (racer == 0)
			{
				racer = RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
			}
			if (racer != 0)
			{
				TriggerExplosionWithRacer(racer, transform);
				const int control = racer->m_control;
				if (control != EControlType_AI && control != EControlType_RemoteAI &&
					control != EControlType_Remote && Network_IsNetworkGame() && GetGameMode() == eGameMode_Online)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Zui Quan", 1, 0);
				}
			}
			return racer;
		}
		if (m_object->m_pFader != 0 && m_showPending != 0)
		{
			m_showPending = 0;
			m_blinking = 0;
			ShowNode(SePtr<SeNodeBase>(m_object.Get()));
			m_showTime = 0.0f;
			m_shown = 1;
		}
	}
	return 0;
}

// OnUpdate: see the states above. A racer within the activate radius but outside the deactivate one
// wakes the hazard up; leaving calms it down again. Time lines that do not exist are skipped.
void CameoBehaviourAnimatedHazard::OnUpdate()
{
	StateBase::OnUpdate();
	if (m_object->m_animator.Get() == 0)
	{
		return;
	}
	UpdateClosestRacers();
	if (m_hazardState != kState_Exploded && m_hazardState != kState_Start)
	{
		UpdateSplinePosition();
		CheckForCollisionWithRacer(0, 0);
	}
	switch (m_hazardState)
	{
	case kState_ActiveStart:
		if (m_animation->m_playing == 0)
		{
			if (PlayTimeLine(g_ActiveIdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveIdle;
			}
			else if (m_phantoms.GetSize() == 0)
			{
				m_hazardState = kState_Exploded;
			}
		}
		break;
	case kState_ActiveEnd:
		if (m_animation->m_playing == 0)
		{
			if (PlayTimeLine(g_IdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_Idle;
			}
			else if (PlayTimeLine(g_MoveHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_Moving;
			}
		}
		break;
	case kState_ActiveIdle:
		if (IsRacerWithinActivateRadius(0) == 0 || IsRacerWithinDeActivateRadius(0) != 0)
		{
			if (PlayTimeLine(g_ActiveEndHash_2, 0, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveEnd;
			}
			else if (PlayTimeLine(g_IdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_Idle;
			}
		}
		break;
	case kState_Idle:
		if (IsRacerWithinActivateRadius(0) != 0 && IsRacerWithinDeActivateRadius(0) == 0)
		{
			if (PlayTimeLine(g_ActiveStartHash, 0, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveStart;
			}
			else if (PlayTimeLine(g_ActiveIdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveIdle;
			}
		}
		break;
	case kState_Moving:
		if (IsRacerWithinActivateRadius(0) != 0 && IsRacerWithinDeActivateRadius(0) == 0)
		{
			if (PlayTimeLine(g_ActiveStartHash, 0, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveStart;
			}
			else if (PlayTimeLine(g_ActiveIdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveIdle;
			}
		}
		break;
	case kState_Exploded:
	{
		const SeInstanceAnimationStreamNode* const timeline = m_animation;
		if (timeline == 0 || timeline->m_playing == 0)
		{
			const float elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_timer;
			m_timer = elapsed;
			const CameoObjectInstanceNode* const object = m_object.Get();
			if (object->m_spawnTime + m_extraTime < elapsed)
			{
				if ((object->m_cameoFlags & 4) != 0)
				{
					m_hazardState = kState_Waiting;
				}
				else
				{
					m_splinePosition = 0.0f;
					m_hazardState = kState_Start;
					SetSplinePostion(0.0f, 1);
				}
			}
		}
		break;
	}
	case kState_Waiting:
		if ((m_object->m_cameoFlags & 4) == 0)
		{
			m_hazardState = kState_Start;
			SetSplinePostion(0.0f, 1);
		}
		break;
	default:
		m_timer = 0.0f;
		for (unsigned int i = 0; i < m_triggers.GetSize(); ++i)
		{
			SeGraphNode* const model = m_triggers[i];
			model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		}
		if (IsRacerWithinActivateRadius(0) != 0 && IsRacerWithinDeActivateRadius(0) == 0)
		{
			if (PlayTimeLine(g_ActiveStartHash, 0, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveStart;
				break;
			}
			if (PlayTimeLine(g_ActiveIdleHash_2, 1, -1.0f) != 0)
			{
				m_hazardState = kState_ActiveIdle;
				break;
			}
		}
		if (PlayTimeLine(g_IdleHash_2, 1, -1.0f) != 0)
		{
			m_hazardState = kState_Idle;
			break;
		}
		m_hazardState = PlayTimeLine(g_MoveHash_2, 1, -1.0f) != 0 ? kState_Moving : kState_Idle;
		break;
	}
	if (m_object->m_pFader != 0)
	{
		UpdateFade();
	}
	UpdateBlink();
}

void CameoBehaviourAnimatedHazard::OnMsg(Message* message)
{
	StateBase::OnMsg(message);
	const int state = m_hazardState;
	if (message->m_id == MSG_REMOTE_HIT_CAMEO && state != kState_Exploded && state != kState_Start)
	{
		CheckForCollisionWithRacer(1, message->m_pPayloadRacer);
	}
}

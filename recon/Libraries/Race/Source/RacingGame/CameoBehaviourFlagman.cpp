#include "CameoBehaviourFlagman.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "CameraManager.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "Track.h"
#include "Libraries/Race/Source/GameDatabase.h"

#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlStringT.h"
#include "TrackHashes.h"
#include <math.h>
#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "CameoBehaviourBase.h"
#include "SeCore/Common/SePtrBase.h"

#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// the flagman's state (m_state): set by OnEnter, SetMoveToStartLine, SetWaveFlag, PlayFinalLapAnimation and PlayFinishAnimation, then stepped by OnUpdate (guessed names)
	enum State
	{
		kState_Idle = 0,
		kState_MoveToStartLine = 1,
		kState_Moving = 2,
		kState_Waiting = 3,
		kState_Wave = 4,
		kState_WaveEnd = 5,
		kState_Leave = 6,
		kState_FinalLap = 7,
		kState_Finish = 8
	};

	// the animation slots (m_anims; m_nextState), named after the .anim file each loads
	enum
	{
		kAnim_StartFlyIn = 0,
		kAnim_StartFlagWave = 1,
		kAnim_StartIntoFlyOut = 2,
		kAnim_StartFlyOut = 3,
		kAnim_CameoFlyIn = 4,
		kAnim_CameoIdle = 5,
		kAnim_CameoFlagWave01 = 6,
		kAnim_CameoFlagWave02 = 7
	};

	// m_animSet: the animation phase, set by Reset, SetMoveToStartLine, SetWaveFlag and PlayFinalLapAnimation
	// (1 is never set). Guessed: the names, from those functions.
	enum
	{
		kAnimSet_None = 0,
		kAnimSet_StartLine = 2,
		kAnimSet_WaveFlag = 3,
		kAnimSet_FinalLap = 4
	};
}

float g_Flagman_FloatHeight = 3.25f;                                         // 0x00B7E180
float g_Flagman_FinalLapCrossSection = 0.5f;                                 // 0x00B7E184
float g_Flagman_FinalLapHeight = -10.5f;                                     // 0x00B7E188
float g_Flagman_RaisedTrackExtra = 35.0f;                                    // 0x00B7E18C

float CameoBehaviourFlagman::CosineInterpolate(float a, float b, float t)
{
	const float f = (1.0f - cosf(static_cast<float>(t * static_cast<double>(kPi)))) * 0.5f;
	return f * b + a * (1.0f - f);
}

void CameoBehaviourFlagman::PlayFlagManAnimation(int state, unsigned int start)
{
	m_nextState = state;
	SeInstanceAnimationStreamNode* const animation = m_anims[state];
	if (animation != 0)
	{
		PlayAnimation(animation, start, 1.0f);
	}
}

void CameoBehaviourFlagman::SetWaveFlag()
{
	m_animSet = kAnimSet_WaveFlag;
	m_elapsed = 0.0f;
	m_state = kState_Wave;
	m_nextState = kAnim_CameoFlagWave02;
	m_timer = 5.0f;
	SeInstanceAnimationStreamNode* const wave = m_anims[kAnim_CameoFlagWave02];
	if (wave != 0)
	{
		PlayAnimation(wave, 0, 1.0f);
	}
}

// The flagman drops his racing line tracker; the cameo behaviour's destructor
// runs after it.

void CameoBehaviourFlagman::PlayFinishAnimation()
{
	if (m_state == kState_Waiting)
	{
		m_state = kState_Finish;
		m_elapsed = 0.0f;
		m_nextState = kAnim_CameoFlagWave01;
		m_timer = 1.0f;
		if (m_anims[kAnim_CameoFlagWave01] != 0)
		{
			PlayAnimation(m_anims[kAnim_CameoFlagWave01], 0, 1.0f);
		}
	}
}

float CameoBehaviourFlagman::GetFloatHeight()
{
	const unsigned int track = g_GameConfig.m_pTrack->m_nameHash;
	float height;
	if (track == HASH_seasidehill2 && m_onFinalLap != 0)
	{
		height = g_Flagman_FinalLapHeight;
	}
	else if (track == HASH_burningrangers
		&& (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLap || RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT))
	{
		height = g_Flagman_RaisedTrackExtra + g_Flagman_FloatHeight;
	}
	else
	{
		height = g_Flagman_FloatHeight;
	}
	return height;
}

CameoBehaviourFlagman::~CameoBehaviourFlagman()
{
}

float CameoBehaviourFlagman::UpdateMoveProgress()
{
	float t = 1.0f - (m_timer - m_elapsed) / m_timer;
	if (t < 0.0f)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	m_elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_elapsed;
	return t;
}

bool CameoBehaviourFlagman::IsAnimationPlaying(int state)
{
	SeInstanceAnimationStreamNode* const animation = m_anims[state];
	return animation != 0 && animation->m_playing != 0;
}

// An SeGraphNode inline (emitted in this file): the node itself when it derives from the class of
// that id (DerivesFrom(const unsigned int&)), else the first match among its next
// siblings, else among its children.

SeGraphNode* SeGraphNode::FindFirstDecendantInternalByType(unsigned int typeId)
{
	if (DerivesFrom(typeId) != 0)
	{
		return this;
	}
	SeGraphNode* const child = m_pNextSibling;
	if (child != 0)
	{
		SeGraphNode* const found = child->FindFirstDecendantInternalByType(typeId);
		if (found != 0)
		{
			return found;
		}
	}
	SeGraphNode* const next = m_pFirstChild;
	return next != 0 ? next->FindFirstDecendantInternalByType(typeId) : 0;
}

void CameoBehaviourFlagman::OnEnter()
{
	Reset();
	CameoBehaviourBase::OnEnter();
	if (m_object.Get() == 0)
	{
		return;
	}
	m_onFinalLap = 0;
	m_object->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	m_object.Get()->m_bInheritTransforms = 0;
	m_object.Get()->m_editFlags = m_object.Get()->m_nodeFlags;
	m_tracker.Reset();
	m_tracker.m_lookAhead = 2;
	m_tracker.m_targetWaypoint = 0xFFFFFFFF;
	m_tracker.UpdatePosition(m_object.Get()->m_world.row[3], 0);
	CameoObjectInstanceNode* const object = m_object.Get();
	for (int i = 0; i < 8; ++i)
	{
		m_anims[i] = 0;
	}
	const char* names[8];
	names[0] = "startrace_flyin.anim";
	names[1] = "startrace_flagwave.anim";
	names[2] = "startrace_intoflyout.anim";
	names[3] = "startrace_flyout.anim";
	names[4] = "cameo_flyin.anim";
	names[5] = "cameo_idle.anim";
	names[6] = "cameo_flagwave01.anim";
	names[7] = "cameo_flagwave02.anim";
	for (int a = 0; a != object->m_animations.GetSize(); ++a)
	{
		SeInstanceAnimationStreamNode* const animation = object->m_animations[a];
		const SlStringT<char> animationName(animation->GetName());
		for (int n = 0; n < 8; ++n)
		{
			if (animationName.FindFirst(names[n]) != -1)
			{
				m_anims[n] = animation;
				break;
			}
		}
	}
	m_pRacer = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
	for (int r = 0; r < RaceHandler::m_iNumActiveRacers; ++r)
	{
		if (RaceHandler::m_ppCar != 0 && r >= 0 && r < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[r];
			if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI &&
				racer->m_control != EControlType_Remote)
			{
				m_pRacer = racer;
				break;
			}
		}
	}
	if (m_pRacer != 0)
	{
		const NavRacingLineTracker* const tracker = &m_pRacer->m_lineTracker;
		if (tracker != 0)
		{
			if (tracker->m_location.m_across > 0.5f)
			{
				m_racerOnNearSide = 0;
			}
			else
			{
				m_racerOnNearSide = 1;
			}
		}
	}
	m_state = kState_Idle;
}

void CameoBehaviourFlagman::UpdateFloatyBob()
{
	static float wave = -3.1415927f;                                        // 0x00B7E1D0
	using namespace SlSimdMath;
	if (m_bobEnabled == 0 || m_object.Get() == 0 || m_state == kState_Idle || m_state == kState_WaveEnd || m_state == kState_Leave || m_state == kState_FinalLap)
	{
		return;
	}
	m_tracker.UpdatePosition(m_object.Get()->m_local.row[3], 0);
	float crossSection = 0.5f;
	if (m_animSet == kAnimSet_FinalLap)
	{
		crossSection = g_Flagman_FinalLapCrossSection;
	}
	SlVector4 up;
	SlVector4 point;
	SlVec(m_tracker.m_location.GetPointOnCrossSection(crossSection, &up).m).Store(&point.X());
	const float height = GetFloatHeight();
	SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	SlVec(SlVec::Splat(height) * SlVec(up) + SlVec(point)).Store(&point.X());
	if (clock->IsFrameStepping() == 0)
	{
		wave = clock->m_frameTime + clock->m_frameTime + wave;
		if (wave > static_cast<double>(kPi))
		{
			wave = -kPi;
		}
		float bob = sinf(wave);
		bob = bob * 0.25f;
		SlVec(SlVec::Splat(bob) * SlVec(up)).Store(&up.X());
	}
	SlMatrix4R matrix = SlMatrix4R::At(&m_object.Get()->m_local);
	SetW(SlVec(point), SlVec(cOne)).Store(&point.X());
	SlVec(SlVec(point) + SlVec(up)).Store(matrix.row[3]);
	CameoObjectInstanceNode* const object = m_object.Get();
	SlSimdMath::CopyMatrix(object->m_local, matrix.AsMatrix4());
	object->m_bLocalChanged = 1;
	object->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
	}
}

void CameoBehaviourFlagman::UpdateScailing()
{
	static float s_fMaxScale = 4.5f;                                        // 0x00B7E1D4
	static float s_fMinScale = 1.8f;                                        // 0x00B7E1DC
	static float s_fMaxDistance = 240.0f;                                   // 0x00B7E1D8
	CameoObjectInstanceNode* const node = m_object.Get();
	const Racer* const racer = m_pRacer;
	if (node == 0 || racer == 0 || RaceHandler::m_pWorld == 0 || RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != 1 || racer->m_view != 0)
	{
		return;
	}
	using namespace SlSimdMath;
	float scale = s_fMinScale;
	const SlMatrix4R local = SlMatrix4R::At(&node->m_local);
	if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
	{
		const GameCamera* const cameras = m_pRacer->m_pGameCamera;
		const ::SlCameraBase* const camera = cameras->m_pCameras[cameras->m_type];
		const float t = LengthSq3(SlVec(camera->m_info.m_position) - SlVec(local.row[3])).X() / (s_fMaxDistance * s_fMaxDistance);
		scale = CosineInterpolate(s_fMinScale, s_fMaxScale, t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t));
	}
	const float step = scale / m_scale;
	SlMat(SlVec(step, 0.0f, 0.0f, 0.0f), SlVec(0.0f, step, 0.0f, 0.0f), SlVec(0.0f, 0.0f, step, 0.0f), SlVec(cWAxis)).Store(m_matrix);
	CameoObjectInstanceNode* const object = m_object.Get();
	Multiply(m_matrix, SlMat(local.AsMatrix4())).Store(object->m_local);
	object->m_bLocalChanged = 1;
	object->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
	}
	m_scale = scale;
}

void CameoBehaviourFlagman::Reset()
{
	using namespace SlSimdMath;
	m_pRacer = 0;
	m_anims[0] = 0;
	m_anims[1] = 0;
	m_anims[2] = 0;
	m_anims[3] = 0;
	m_anims[4] = 0;
	m_anims[5] = 0;
	m_anims[6] = 0;
	m_anims[7] = 0;
	m_racerOnNearSide = 0;
	m_state = kState_Idle;
	m_animSet = kAnimSet_None;
	SlVec::Splat(0.0f).Store(&m_moveFrom.X());
	SlVec::Splat(0.0f).Store(&m_moveTo.X());
	m_timer = 0.0f;
	m_elapsed = 0.0f;
	m_faceRacer = 1;
	StoreIdentity(m_matrix);
	m_scale = 1.0f;

	// put the node back to the identity transform
	CameoObjectInstanceNode* const node = m_object.Get();
	if (node != 0)
	{
		SlSimdMath::CopyMatrix(node->m_local, m_matrix);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
	}
	m_waveCount = 2;
}

void CameoBehaviourFlagman::EnsureNoRotationOnModel()
{
	if (SeInstanceEntityNode::m_SE_RTTI.m_classId == 0)
	{
		return;
	}
	SeGraphNode* const firstChild = m_object.Get()->m_pFirstChild;
	if (firstChild == 0)
	{
		return;
	}
	SeInstanceTransformNode* const model = static_cast<SeInstanceTransformNode*>(firstChild->FindFirstDecendantInternalByType(SeInstanceEntityNode::m_SE_RTTI.m_classId));
	if (model == 0)
	{
		return;
	}
	// local and world matrices both to identity
	const SlSimdMath::SlVec row0(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));
	const SlSimdMath::SlVec row1(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));
	const SlSimdMath::SlVec row2(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
	const SlSimdMath::SlVec row3(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
	model->SignalDirty();
	model->m_bLocalChanged = 1;
	row0.Store(model->m_local.row[0]);
	row1.Store(model->m_local.row[1]);
	row2.Store(model->m_local.row[2]);
	row3.Store(model->m_local.row[3]);
	model->SignalDirty();
	row0.Store(model->m_world.row[0]);
	row1.Store(model->m_world.row[1]);
	row2.Store(model->m_world.row[2]);
	row3.Store(model->m_world.row[3]);
}

CameoBehaviourFlagman::CameoBehaviourFlagman()
{
	Reset();
}

void CameoBehaviourFlagman::OnUpdate()
{
	using namespace SlSimdMath;
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_state != GameManager::kState_Racing || m_object.Get() == 0)
	{
		return;
	}
	CameoObjectInstanceNode* const node = m_object.Get();
	switch (m_state)
	{
	case kState_MoveToStartLine:
		PlayFlagManAnimation(kAnim_StartFlyIn, 1);
		m_elapsed = 0.0f;
		m_state = kState_Moving;
		break;
	case kState_Moving:
		if (m_nextState == kAnim_StartFlyIn)
		{
			const float t = UpdateMoveProgress();
			m_elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_elapsed;
			SlVector4 position;
			SlVector4_Lerp(&position, &m_moveFrom, &m_moveTo, t);
			m_tracker.UpdatePosition(position, 0);
			SlVector4 upStore;
			SlVector4 point;
			SlVec(m_tracker.m_location.GetPointOnCrossSection(0.5f, &upStore).m).Store(&point.X());
			const SlVec up(&upStore.X());
			const float height = GetFloatHeight();
			SlVec(SlVec::Splat(height) * up + SlVec(point)).Store(&point.X());
			SlMatrix4R matrix;
			SetW(SlVec(point), SlVec(1.0f, 1.0f, 1.0f, 1.0f)).Store(matrix.row[3]);
			SlVector4 forward;
			if (m_faceRacer == 0)
			{
				m_tracker.m_location.GetTrackDir(&forward);
				forward = SlSimdMath::SlVec(forward) * -1.0f;
			}
			else
			{
				// towards the racer, level
				SlVector4 toRacer = SlVec(m_pRacer->GetPhysPosition()) - m_object.Get()->m_world.row[3];
				toRacer.Y() = 0.0f;
				forward = Normalise3(SlSimdMath::SlVec(toRacer));
			}
			Cross3(up, SlSimdMath::SlVec(forward)).Store(matrix.row[0]);
			up.Store(matrix.row[1]);
			SlSimdMath::SlVec(forward).Store(matrix.row[2]);
			CameoObjectInstanceNode* const object = m_object.Get();
			SlSimdMath::CopyMatrix(object->m_local, matrix.AsMatrix4());
			object->m_bLocalChanged = 1;
			object->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
			}
			m_scale = 1.0f;
			if (t == 1.0f)
			{
				m_state = kState_Waiting;
			}
		}
		break;
	case kState_Wave:
		if (!IsAnimationPlaying(m_nextState))
		{
			if (--m_waveCount < 1)
			{
				PlayFlagManAnimation(kAnim_StartIntoFlyOut, 0);
				m_state = kState_WaveEnd;
			}
			else
			{
				PlayFlagManAnimation(m_nextState, 0);
			}
		}
		break;
	case kState_WaveEnd:
		if (m_nextState == kAnim_StartIntoFlyOut && !IsAnimationPlaying(kAnim_StartIntoFlyOut))
		{
			PlayFlagManAnimation(kAnim_StartFlyOut, 0);
			m_state = kState_Leave;
		}
		break;
	case kState_Leave:
		if (!IsAnimationPlaying(m_nextState))
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
		break;
	case kState_FinalLap:
	case kState_Finish:
		if (!IsAnimationPlaying(m_nextState))
		{
			PlayFlagManAnimation(kAnim_CameoIdle, 1);
			m_state = kState_Waiting;
		}
		break;
	}
	UpdateFloatyBob();
	UpdateScailing();
}

void CameoBehaviourFlagman::OnExit()
{
}

void CameoBehaviourFlagman::SetMoveToStartLine(float time)
{
	using namespace SlSimdMath;
	if (m_pRacer != 0 && RaceHandler::m_pTrack != 0 && RaceHandler::m_pTrack->IsRollingStart() != 0)
	{
		return;
	}
	m_elapsed = 0.0f;
	m_animSet = kAnimSet_StartLine;
	m_state = kState_MoveToStartLine;
	m_timer = time;
	CameoObjectInstanceNode* const node = m_object.Get();
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	EnsureNoRotationOnModel();
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_pRacer->m_pRacerStats != 0 && m_pRacer->m_pRacerStats->m_pStartInfo != 0)
	{
		NavRacingLineLocation unused;
		NavRacingLineLocation location;
		float distance = g_Flagman_FinalLapCrossSection;
		SlVec(m_pRacer->m_pRacerStats->m_pStartInfo->m_tracker.GetPointDownRacingLine(-2.0f, &location, &distance, 0, 0).m).Store(&m_moveTo.X());
		SlVec(&m_object.Get()->m_world.row[3].X()).Store(&m_moveFrom.X());
		SlVector4 side;
		location.GetTrackUp(&side);
		const float height = GetFloatHeight();
		SlVec(SlVec(m_moveTo) + SlVec::Splat(height) * SlVec(side)).Store(&m_moveTo.X());
	}
	NavRacingLineTracker* const racerTracker = &m_pRacer->m_lineTracker;
	if (racerTracker != 0)
	{
		NavRacingLineLocation location;
		float distance = g_Flagman_FinalLapCrossSection;
		racerTracker->GetPointDownRacingLine(5.0f, &location, &distance, 0, 0);
		SlVector4 side;
		location.GetTrackUp(&side);
		const float height = GetFloatHeight();
		SlVec(SlVec(location.m_position) + SlVec::Splat(height) * SlVec(side)).Store(&m_moveFrom.X());
		SlMatrix4R matrix;
		location.GetTrackUp(&matrix.AsMatrix4().row[1]);
		location.GetTrackSide(&matrix.AsMatrix4().row[0]);
		m_tracker.m_location.GetTrackDir(&matrix.AsMatrix4().row[2]);
		SlVec(SlVec::Splat(-1.0f) * SlVec(matrix.row[2])).Store(matrix.row[2]);
		const __m128 from = SlSimdMath::SlVec(m_moveFrom).m;
		SlSimdMath::SlVec(_mm_shuffle_ps(from, _mm_unpackhi_ps(from, SlVec(cOne).m), 0xC4)).Store(matrix.row[3]);
		CameoObjectInstanceNode* const object = m_object.Get();
		SlSimdMath::CopyMatrix(object->m_local, matrix.AsMatrix4());
		object->m_bLocalChanged = 1;
		object->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
		}
		m_scale = 1.0f;
	}
}

void CameoBehaviourFlagman::PlayFinalLapAnimation(Racer* racer)
{
	using namespace SlSimdMath;
	if (m_animSet == kAnimSet_FinalLap || racer == 0)
	{
		return;
	}
	m_onFinalLap = 1;
	EnsureNoRotationOnModel();
	if (racer->m_pRacerStats != 0 && racer->m_pRacerStats->m_pStartInfo != 0)
	{
		NavRacingLineLocation location;
		float distance = g_Flagman_FinalLapCrossSection;
		SlVec(racer->m_pRacerStats->m_pStartInfo->m_tracker.GetPointDownRacingLine(-2.0f, &location, &distance, 0, 0).m).Store(&m_moveTo.X());
		const VehicleStartInfo* const startInfo = racer->m_pRacerStats->m_pStartInfo;
		m_tracker.SetFixedRacingLine(startInfo->m_tracker.m_location.m_pLine, startInfo->m_tracker.m_location.m_segment, 1);
		m_tracker.UpdatePosition(m_moveTo, 0);
		SlVector4 dir;
		SlVec(m_tracker.m_location.GetPointOnCrossSection(0.5f, &dir).m).Store(&m_moveTo.X());
		const SlVec up(&dir.X());
		const float height = GetFloatHeight();
		SlVec(SlVec(m_moveTo) + SlVec::Splat(height) * up).Store(&m_moveTo.X());
		SlVector4 forward;
		m_tracker.m_location.GetTrackDir(&forward);
		const SlVec back = SlVec(forward) * -1.0f;
		SlMatrix4R matrix;
		Cross3(up, back).Store(matrix.row[0]);
		up.Store(matrix.row[1]);
		back.Store(matrix.row[2]);
		SetW(SlVec(m_moveTo), SlVec(cOne)).Store(matrix.row[3]);
		CameoObjectInstanceNode* const object = m_object.Get();
		SlSimdMath::CopyMatrix(object->m_local, matrix.AsMatrix4());
		object->m_bLocalChanged = 1;
		object->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_object.Get()->m_initialMatrix, m_object.Get()->m_local);
		}
		m_scale = 1.0f;
		PlayFlagManAnimation(kAnim_CameoFlyIn, 0);
	}
	CameoObjectInstanceNode* const node = m_object.Get();
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	m_animSet = kAnimSet_FinalLap;
	m_state = kState_FinalLap;
}

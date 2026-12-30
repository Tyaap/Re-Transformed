#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponAnim_UFO.h"
#include "GameEffectsManager.inl"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeTickRate.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SeCore/Common/SePtrBase.h"
#include "WeaponHelpers.h"
#include "Libraries/Race/Source/WeaponSetup_UFOAnim.h"
#include "Libraries/Race/Source/World.h"
#include "SeCore/Common/SeNodeBase.h"
#include "GameEffectVapourTrail.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlMaths/Common/SlVector4.h"
#include "WeaponObject.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/WeaponFx.h"
#include "WeaponFxClasses.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <new>
#include <math.h>

namespace
{
	// the animations of the weapon's GameEffectAnimation (the hover again when the beam stops). Guessed: the names.
	enum
	{
		kAnim_Appear = 0,
		kAnim_Leave = 1,
		kAnim_Hover = 2,
		kAnim_BeamOn = 3
	};

	const float kNoTargetDistance = 200.0f;

	const float kLeaveClimb = 5.0f;
	const double kLeadMargin = 1.5;

	const float kStillSpeed = 0.01f;

	const float kTrailFadeTime = 5.0f;
	const float kTrailQuarter = 0.25f;

	const float kVapourTrailWidth = 2.0f;

	const float kLeaveBeamTime = 5.0f;
	const float kDefaultAhead = 25.0f;
	const double kPerHour = 1.0f / 3600.0f;               // a float value, held as a double
	const double kSecondsAMinute = 60.0;                  // not in the original: the accelerations by the time
	const float kClimbUpdates = 60.0f;                    // not in the original: the updates a second that added the climb

	enum MoveState
	{
		kMove_Track,
		kMove_Approach,
		kMove_Direct,
		kMove_Leave
	};

	// the UFO effect group the racer uses (the warp definition type) is
	// searched in its main context for the asset in the given column; a model or particle system
	// asset gives its name's hash (0 when there is none).
	unsigned int GetModelDefinitionUid(Racer* racer, unsigned int column)
	{
		const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(*racer, WeaponFx::FxDefinitionType_Warp);
		if (group == 0 || group->GetDefinition(WeaponFx::Context_Main) == 0)
		{
			return 0;
		}
		const WeaponFx::FxDefinition* const definition = group->GetDefinition(WeaponFx::Context_Main);
		for (unsigned int i = 0; i < definition->m_assets.size(); ++i)
		{
			WeaponFx::FxAsset& asset = const_cast<WeaponFx::FxAsset&>(definition->m_assets[i]);
			if (asset.m_column.GetHash() == column &&
				(asset.m_type == WeaponFx::AssetType_Model || asset.m_type == WeaponFx::AssetType_ParticleSystem))
			{
				return asset.m_name.GetHash();
			}
		}
		return 0;
	}
}

// a new racer to chase is taken only while the UFO is still tracking (move state 0)
void WeaponAnim_UFO::SetTarget(Racer* racer)
{
	if (racer != 0 && m_moveState == kMove_Track && m_pTargetRacer != racer)
	{
		m_pTargetRacer = racer;
	}
}

// the UFO goes straight for its target (move state 2) and its trail restarts.
void WeaponAnim_UFO::MoveDirectToTarget()
{
	m_moveState = kMove_Direct;
	if (m_pTrailSystem != 0 && m_pTrailSystem->IsValid() != 0)
	{
		m_pTrailSystem->Restart();
		m_pTrailSystem->Start(0.0f);
	}
}

void WeaponAnim_UFO::UpdateRacingLineOffset(float step)
{
	const bool raise = m_wantedLineOffset > 0.0f ? m_lineOffset < m_wantedLineOffset : !(m_wantedLineOffset < m_lineOffset);
	if (raise)
	{
		m_lineOffset = m_lineOffset + step;
		if (m_wantedLineOffset < m_lineOffset)
		{
			m_lineOffset = m_wantedLineOffset;
		}
	}
	else
	{
		m_lineOffset = m_lineOffset - step;
		if (m_lineOffset < m_wantedLineOffset)
		{
			m_lineOffset = m_wantedLineOffset;
		}
	}
}

// how far the second point lies above the first along the given up axis
// (the length of the difference times the cosine of its direction with the axis).
float WeaponAnim_UFO::CalcYDiffInTrackSpace(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	const SlVec difference = SlVec(to) - SlVec(from);
	const SlVec lengthSq = Dot3(difference, difference);
	const SlVec inverse = SplatX(InvLength(lengthSq));
	const SlVec cosine = Dot3(inverse * difference, SlVec(up));
	return (lengthSq * inverse * cosine).X();
}

void WeaponAnim_UFO::UpdateOrientation()
{
	using namespace SlSimdMath;
	SlVec heading(m_heading);
	if (m_moveState == kMove_Leave)
	{
		heading = SlVec(m_transform.row[2]);
	}
	SlVector4 up;
	m_location.GetTrackUp(&up);
	const SlVec right = Normalise3(Cross3(SlVec(up), heading));
	const SlVec forward = Normalise3(Cross3(right, SlVec(up)));
	right.Store(m_transform.row[0]);
	m_transform.row[1] = up;
	forward.Store(m_transform.row[2]);
}

void WeaponAnim_UFO::UpdateNavTracker(float)
{
	m_location = m_pOwner->m_tracker.m_location;
	m_location.LocalToWorldSurface();
}

void WeaponAnim_UFO::MoveToNewTarget()
{
	m_blend = 0.0f;
	m_moveState = kMove_Track;
	m_pTargetRacer = 0;
	m_targetPassed = 0;
}

void WeaponAnim_UFO::InitUFOMovement()
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup != 0)
	{
		m_acceleration = setup->m_speed;
		m_braking = setup->m_backSpeed;
		CopyMatrix(m_transform, racer->GetPhysicsBody()->m_shapeTransform);
		m_heading = m_transform.row[2];
		if (m_targetIndex != 0)
		{
			m_acceleration = -m_braking;
			m_braking = 0.0f;
			m_hoverPoint = m_pRacer->GetPhysPosition();
		}
		m_velocity = m_pRacer->GetLinVelocity();
		const SlVec velocity(m_velocity);
		m_forwardSpeed = Sqrt(Dot3(velocity, velocity)).X();
		m_hoverOffset.Y() = setup->m_hoverUp;
		m_hoverOffset.Z() = setup->m_hoverForward;
	}
	const SlVec hover(m_hoverOffset);
	const SlVector4 forward = SplatZ(hover) * m_transform.row[2];
	const SlVector4 across = SplatY(hover) * m_transform.row[1] + SplatX(hover) * m_transform.row[0];
	const SlVector4& position = m_pRacer->GetPhysPosition();
	m_lineOffset = 0.0f;
	(SlVec(across) + SlVec(forward) + position).Store(m_position);
	const WeaponObject* const owner = m_pOwner;
	if (owner != 0)
	{
		m_lineOffset = owner->m_tracker.m_location.GetRacingLineOffset(0);
	}
	m_wantedLineOffset = 0.0f;
}

void WeaponAnim_UFO::PlayAnimBeamOn(GameEffectAnimation* animation)
{
	if (animation != 0 && animation->m_pRoot != 0)
	{
		animation->PlayAnimation(kAnim_BeamOn, false);
	}
}

void WeaponAnim_UFO::PlayAnimBeamOff(GameEffectAnimation* animation)
{
	if (animation != 0 && animation->m_pRoot != 0)
	{
		animation->PlayAnimation(kAnim_Hover, false);
	}
}

void WeaponAnim_UFO::PlayAnimDisappear(GameEffectAnimation* animation)
{
	if (animation == 0 || m_pSetup == 0)
	{
		return;
	}
	if (m_animState == 0)
	{
		m_animState = 1;
	}
	if (m_pBeamSystem != 0 && m_pBeamSystem->IsValid() != 0)
	{
		m_pBeamSystem->SetSystemActive(m_pBeamSystem->GetSystem()->Get(), false);
		m_pBeamSystem->Reparent(0);
	}
}

void WeaponAnim_UFO::UpdateStates()
{
	if (m_targetIndex != 0)
	{
		if (m_moveState != kMove_Leave)
		{
			m_moveState = kMove_Direct;
		}
		m_pTargetRacer = 0;
		return;
	}
	if (m_moveState == kMove_Leave)
	{
		return;
	}
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup != 0 && m_targetPassed == 0 && m_distanceLeft < setup->m_approachDistance)
	{
		m_moveState = kMove_Approach;
	}
	if (m_moveState == kMove_Approach && m_distanceLeft < 0.0f)
	{
		m_targetPassed = 1;
	}
}

void WeaponAnim_UFO::UpdateSteering(float dt)
{
	using namespace SlSimdMath;
	switch (m_moveState)
	{
	case kMove_Approach:
	{
		if (!(m_distanceLeft > 0.0f))
		{
			return;
		}
		const SlVec toTarget = SlVec(m_targetPosition) - SlVec(m_position);
		m_blend = m_blend + dt;
		const SlVec direction = Normalise3(toTarget);
		if (m_blend < 0.0f)
		{
			m_blend = 0.0f;
		}
		else if (m_blend > 1.0f)
		{
			m_blend = 1.0f;
		}
		const SlVec heading(m_heading);
		// (the original's share an update as a rate a second, SeTickRate)
		const float turn = SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(m_blend), dt);
		(SlVec::Splat(turn) * (direction - heading) + heading).Store(m_heading);
		return;
	}
	case kMove_Direct:
	{
		Racer* const racer = m_pTargetRacer;
		if (racer == 0)
		{
			return;
		}
		const SlVector4 velocity = racer->GetLinVelocity();
		const SlVec lengthSq = Dot3(SlVec(velocity), SlVec(velocity));
		const SlVec inverse = SplatX(InvLength(lengthSq));
		SlVec direction = inverse * SlVec(velocity);
		if (!((lengthSq * inverse).X() > kStillSpeed))
		{
			direction = SlVec(m_pTargetRacer->GetPhysicsBody()->m_shapeTransform.row[2]);
		}
		const SlVec turn = direction - SlVec(m_heading);
		float rate = 1.0f;
		if (m_pSetup != 0)
		{
			// (SeTickRate: the original's rate * dt, the same after a second at any rate)
			rate = SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(m_pSetup->m_turnRate), dt);
			if (rate < 0.0f)
			{
				rate = 0.0f;
			}
		}
		(SlVec::Splat(rate) * turn + SlVec(m_heading)).Store(m_heading);
		return;
	}
	}
	const SlVec toTarget = SlVec(m_targetPosition) - SlVec(m_position);
	SetW(Normalise3(toTarget), SlVec::Splat(0.0f)).Store(m_heading);
}

// in the frame of the track surface at the UFO's location, the
// height of the UFO above the given point less the setup's hover height is
// corrected by the given rate over the frame, along the surface's up row.
void WeaponAnim_UFO::AdjustVerticalPosition(float dt, float rate, const SlSimdMath::SlVector4& point)
{
	using namespace SlSimdMath;
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	SlMatrix4A surface;
	m_location.GetMatrixOnSurface(&surface.AsMatrix4());
	surface.r3.W() = 1.0f;
	const SlVector4 localPoint = InverseTransformPoint(point, surface.AsMatrix4());
	const SlVector4 localUfo = InverseTransformPoint(m_position, surface.AsMatrix4());
	const float above = localUfo.Y() - localPoint.Y() - setup->m_hoverHeight;
	const float correction = -above * SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(rate), dt);
	(SlVec::Splat(correction) * SlVec(surface.r1) + SlVec(m_position)).Store(m_position);
}

void WeaponAnim_UFO::UpdateAnimStates(GameEffectAnimation* animation, float)
{
	if (animation == 0)
	{
		return;
	}
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	if (m_animState == 1 && m_lastAnimState != 1)
	{
		animation->PlayAnimation(kAnim_Leave, false);
		m_beamTime = kLeaveBeamTime;
		m_forwardSpeed = 0.0f;
		m_velocity = g_SlVector4_Zero;
		m_moveState = m_leaving == 0 ? kMove_Track : kMove_Leave;
		m_climbRate = static_cast<float>(setup->m_speedMph * static_cast<double>(kMphToMetresPerSecond) * kPerHour);
	}
	m_lastAnimState = m_animState;
}

// the target point brought to the UFO's height along the cross section's down axis at the UFO's location; when this
// frame's move would pass it, the speed is cut to land on it (true).
int WeaponAnim_UFO::LimitSpeedToHitTargetPosition(float& speed, float dt)
{
	using namespace SlSimdMath;
	SlVector4 crossSection;
	m_location.GetTrackUp(&crossSection);
	SlVector4 down = Xor(SignMask(), SlVec(crossSection));
	const float rise = CalcYDiffInTrackSpace(m_position, m_targetPosition, down);
	const SlVec level = SlVec::Splat(rise) * SlVec(down) + SlVec(m_position);
	const SlVec apart = SlVec(m_targetPosition) - level;
	const float distance = Sqrt(Dot3(apart, apart)).X();
	if (distance < speed * dt)
	{
		speed = 1.0f / dt * distance;
		return 1;
	}
	return 0;
}

SlSimdMath::SlVector4 WeaponAnim_UFO::GetTargetSplinePoint()
{
	float ahead = kDefaultAhead;
	if (m_pSetup != 0)
	{
		ahead = m_pSetup->m_aheadDistance;
	}
	m_pOwner->m_tracker.GetPointDownRacingLine(ahead, &m_targetLocation, &m_lineOffset, 0, 0);
	const SlSimdMath::SlVector4 point(m_targetLocation.LocalToWorldSurface()->m_position);
	m_targetSplinePoint = point;
	return point;
}

void WeaponAnim_UFO::UpdateVelocity(float dt)
{
	using namespace SlSimdMath;
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	// (the setup's accelerations are in mph a minute: the original took 1 / 3600 of them at each of its 60 updates a second)
	const SlVec accelerate = _mm_set_ss(static_cast<float>(m_acceleration * static_cast<double>(kMphToMetresPerSecond) * dt / kSecondsAMinute));
	const SlVec brake = _mm_set_ss(static_cast<float>(m_braking * static_cast<double>(kMphToMetresPerSecond) * dt / kSecondsAMinute));
	Racer* const racer = m_pTargetRacer;
	if (racer != 0)
	{
		const SlVec velocity(racer->GetLinVelocity());
		const float racerSpeed = Sqrt(Dot3(velocity, velocity)).X();
		const int state = m_moveState;
		if (state == kMove_Approach)
		{
			if (m_distanceLeft < 0.0f && m_forwardSpeed >= racerSpeed)
			{
				m_forwardSpeed = m_forwardSpeed - brake.X();
			}
			else
			{
				m_forwardSpeed = m_forwardSpeed + accelerate.X();
			}
			if (LimitSpeedToHitTargetPosition(m_forwardSpeed, dt) != 0)
			{
				m_targetPassed = 1;
			}
		}
		else if (state == kMove_Direct)
		{
			m_forwardSpeed = racerSpeed;
		}
		else
		{
			m_forwardSpeed = m_forwardSpeed + accelerate.X();
		}
	}
	else
	{
		m_forwardSpeed = m_forwardSpeed + accelerate.X();
	}
	const float topSpeed = static_cast<float>(setup->m_topSpeedMph * static_cast<double>(kMphToMetresPerSecond));
	if (m_forwardSpeed < 0.0f)
	{
		m_forwardSpeed = 0.0f;
	}
	if (m_forwardSpeed > topSpeed)
	{
		m_forwardSpeed = topSpeed;
	}
	SlVec direction(m_transform.row[2]);
	float climb = m_climbRate;
	if (m_moveState == kMove_Leave)
	{
		// leaving, the climb adds to the speed all the time, so it is an acceleration; else it is a speed of its own
		climb = climb * kClimbUpdates * dt;
		const SlVec current(m_velocity);
		direction = SlVec(m_transform.row[1]);
		m_forwardSpeed = Sqrt(Dot3(current, current)).X();
	}
	(SlVec::Splat(m_forwardSpeed) * direction).Store(m_velocity);
	(SlVec::Splat(climb) * SlVec(m_transform.row[1]) + SlVec(m_velocity)).Store(m_velocity);
}

SlSimdMath::SlVector4 WeaponAnim_UFO::GetTargetPoint()
{
	using namespace SlSimdMath;
	SlVector4 point = SlVec(g_SlVector4_Zero);
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return point;
	}
	if (m_moveState == kMove_Track)
	{
		point = GetTargetSplinePoint();
	}
	const int state = m_moveState;
	if (state == kMove_Leave)
	{
		return SlVec::Splat(kLeaveClimb) * SlVec(m_transform.row[1]) + SlVec(m_position);
	}
	if (state == kMove_Approach && m_pTargetRacer != 0)
	{
		point = SlVec(m_pTargetRacer->GetPhysPosition());
	}
	SlVector4 crossSection;
	m_targetLocation.GetTrackUp(&crossSection);
	SlVector4 trackDir;
	m_targetLocation.GetTrackDir(&trackDir);
	SlVec result = SlVec::Splat(m_hoverOffset.Y()) * SlVec(crossSection) + SlVec(point);
	if (m_distanceLeft > setup->m_lead * kLeadMargin)
	{
		result = SlVec::Splat(-setup->m_lead) * SlVec(trackDir) + result;
	}
	return result;
}

void WeaponAnim_UFO::Reset()
{
	m_spin = 0.0f;
	m_pSetup = 0;
	m_distanceLeft = 0.0f;
	using namespace SlSimdMath;
	m_acceleration = 10.0f;
	SlVec::Splat(0.0f).Store(m_targetPosition);
	SlVec(0.0f, 3.0f, 0.0f, 0.0f).Store(m_hoverOffset);
	SlVec(g_SlVector4_Zero).Store(m_velocity);
	SlVec(g_SlVector4_Zero).Store(m_position);
	m_transform.row[0] = g_SlMatrix4_Identity.row[0];
	m_transform.row[1] = g_SlMatrix4_Identity.row[1];
	m_transform.row[2] = g_SlMatrix4_Identity.row[2];
	m_transform.row[3] = g_SlMatrix4_Identity.row[3];
	m_forwardSpeed = 0.0f;
	m_climbRate = 0.0f;
	m_targetPassed = 0;
	m_wantedLineOffset = 0.0f;
	m_moveState = kMove_Track;
	m_beamTime = 0.0f;
	m_leaving = 0;
	m_mode = 1;
	m_animState = 0;
	m_lastAnimState = 0;
	m_pTargetRacer = 0;
	m_blend = 0.0f;
	SlVec(g_SlVector4_ZAxis).Store(m_heading);
	m_targetIndex = 0;
	m_bob = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_hoverPoint);
	m_pNode = 0;
	m_targetLocation.Clear();
}

void WeaponAnim_UFO::Initialise(Racer* racer, WeaponSetup_UFOAnim* setup, unsigned int target)
{
	Reset();
	m_pSetup = setup;
	m_targetIndex = target;
	m_pRacer = racer;
	InitUFOMovement();
}

GameEffectAnimation* WeaponAnim_UFO::CreateAnim(unsigned int)
{
	static const unsigned int ufoModel = SlStringIdHash<72>::Calc("assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01.model", kFnvOffsetBasis);
	static const unsigned int ufoAnim1 = SlStringIdHash<122>::Calc(
		"assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01|se_animator_ufo_01|se_anim_stream_ufo_01|weapon_on.anim", kFnvOffsetBasis);
	static const unsigned int ufoAnim2 = SlStringIdHash<123>::Calc(
		"assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01|se_animator_ufo_01|se_anim_stream_ufo_01|weapon_off.anim", kFnvOffsetBasis);
	static const unsigned int ufoAnim3 = SlStringIdHash<124>::Calc(
		"assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01|se_animator_ufo_01|se_anim_stream_ufo_01|weapon_idle.anim", kFnvOffsetBasis);
	static const unsigned int ufoAnim4 = SlStringIdHash<126>::Calc(
		"assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01|se_animator_ufo_01|se_anim_stream_ufo_01|weapon_idle02.anim", kFnvOffsetBasis);
	GameEffectAnimation* const animation = new (16) GameEffectAnimation();
	if (animation == 0)
	{
		return 0;
	}
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
	SePtr<SeGraphNode> parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (parent.Get() != 0)
	{
		animation->Instance(ufoModel, parent.Get());
		animation->AddAnimation(ufoAnim1, 0);
		animation->AddAnimation(ufoAnim2, 0);
		animation->AddAnimation(ufoAnim3, 1);
		animation->AddAnimation(ufoAnim4, 1);
		animation->m_options = GameEffectAnimation::kOption_KeepAlive;
	}
	return animation;
}

void WeaponAnim_UFO::PlayAnimAppear(GameEffectAnimation* animation)
{
	if (animation == 0 || animation->m_pRoot == 0)
	{
		return;
	}
	m_beamTime = 300.0f;
	animation->m_pRoot->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	animation->PlayAnimation(kAnim_Appear, false);
	animation->PlayAnimation(kAnim_Hover, true);
	if (m_pBeamSystem != 0 && m_pBeamSystem->IsValid() != 0)
	{
		m_pBeamSystem->Restart();
		m_pBeamSystem->Start(0.0f);
	}
}

void WeaponAnim_UFO::DestroyAnimEffect(GameEffectAnimation* animation)
{
	if (animation != 0)
	{
		WeaponHelpers::StopParticleSystem(m_pTrailSystem);
		m_pTrailSystem = 0;
		WeaponHelpers::StopParticleSystem(m_pBeamSystem);
		m_pBeamSystem = 0;
		RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(animation);
	}
	SeInstanceNodeVapourTrail* const node = m_pNode.Get();
	if (node != 0)
	{
		node->Stop();
		m_pNode->m_lingerTime = 2.0f;
		m_pNode = 0;
	}
}

void WeaponAnim_UFO::UpdatePosition(float dt)
{
	using namespace SlSimdMath;
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	float rate = setup->m_heightRate;
	if (m_targetIndex != 0)
	{
		if (m_moveState != kMove_Leave && m_pRacer != 0)
		{
			const SlVector4 hoverPoint = SlVec(m_hoverPoint);
			AdjustVerticalPosition(dt, rate, hoverPoint);
			m_bob = m_bob - setup->m_bobRate * dt;
			if (setup->m_bobLimit < m_bob + m_hoverOffset.Z())
			{
				const float back = -setup->m_bobRate * dt;
				const SlVec forward(m_pRacer->GetPhysicsBody()->m_shapeTransform.row[2]);
				(SlVec::Splat(back) * forward + SlVec(m_position)).Store(m_position);
			}
		}
	}
	else
	{
		switch (m_moveState)
		{
		case kMove_Approach:
			if (m_distanceLeft < setup->m_approachDistance)
			{
				float share = m_distanceLeft / setup->m_approachDistance;
				if (share < 0.0f)
				{
					share = 0.0f;
				}
				else if (share > 1.0f)
				{
					share = 1.0f;
				}
				const float ease = (static_cast<float>(cos(static_cast<float>(share * static_cast<double>(kPi)))) + 1.0f) * 0.5f;
				rate = ease * setup->m_heightRate;
			}
			// falls through: the approach also chases
		case kMove_Direct:
			if (m_pTargetRacer != 0)
			{
				const SlVector4 chased = SlVec(m_pTargetRacer->GetPhysPosition());
				AdjustVerticalPosition(dt, rate, chased);
			}
			break;
		}
	}
	(SlVec::Splat(dt) * SlVec(m_velocity) + SlVec(m_position)).Store(m_position);
	m_position.W() = 1.0f;
	m_transform.row[3] = m_position;
	const WeaponObject* const owner = m_pOwner;
	if (owner == 0)
	{
		return;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const node = owner->m_pAudio;
	if (node == 0)
	{
		return;
	}
	for (unsigned int row = 0; row < 4; ++row)
	{
		node->m_world.row[row] = m_transform.row[row];
	}
	node->SignalDirty();
	m_pOwner->m_pAudio->OnUpdateWorldTransform();
}

void WeaponAnim_UFO::UpdateModelTransform(GameEffectAnimation* animation, float dt)
{
	using namespace SlSimdMath;
	if (animation == 0)
	{
		return;
	}
	const WeaponSetup_UFOAnim* const setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	SlMatrix4A spin;
	CopyMatrix(spin, g_SlMatrix4_Identity);
	SlMatrix_RotateLocalY(m_spin, spin.AsMatrix4());
	SlMatrix4A model;
	Multiply(SlMat(spin.AsMatrix4()), SlMat(m_transform)).Store(model);
	m_spin = dt + dt + m_spin;
	if (m_pOwner != 0)
	{
		const SlSimdFloat scale(setup->m_modelScale);
		WeaponObject::CreateScaleModel(&model.AsMatrix4(), scale, scale, scale);
	}
	SeInstanceTransformNode* const node = animation->m_pRoot;
	if (node == 0)
	{
		return;
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	CopyMatrix(node->m_local, model.AsMatrix4());
}

void WeaponAnim_UFO::UpdateTargetPoint()
{
	m_targetPosition = GetTargetPoint();
	Racer* const racer = m_pTargetRacer;
	if (racer != 0 && &racer->m_lineTracker != 0)
	{
		m_targetLocation = racer->m_lineTracker.m_location;
	}
	Racer* const chased = m_pTargetRacer;
	if (chased != 0 && &chased->m_lineTracker != 0 && m_pOwner != 0)
	{
		m_distanceLeft = m_pOwner->m_tracker
			.GetTrackDistToMetres(&chased->m_lineTracker);
		return;
	}
	m_distanceLeft = kNoTargetDistance;
}

WeaponAnim_UFO::WeaponAnim_UFO()
{
	m_pOwner = 0;
	m_pRacer = 0;
	m_pTrailSystem = 0;
	m_pBeamSystem = 0;
	Reset();
}

// the trail is let go, then (in a race world) an instance of the game effects' vapour trail definition is made
// under the parent, attached to it at its origin and set up: half the given width, 0.25 at two places, the trail colour, the
// fade time 5 s, the material and texture named, mode 2, and started.
void WeaponAnim_UFO::SetupVapourTrail(SeInstanceTransformNode* parent, char* material, char* texture,
	SePtr<SeInstanceNodeVapourTrail>& trail, float width)
{
	using namespace SlSimdMath;
	trail = 0;
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> definition(RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition().Get());
	SeNodeBase* const node = definition.Get();
	if (node == 0)
	{
		return;
	}
	const SePtr<SeInstanceNodeVapourTrail> instanced(static_cast<SeDefinitionNode*>(node)->Instance(0, parent, 1));
	SeInstanceNodeVapourTrail* const created = instanced.Get();
	if (created == 0)
	{
		return;
	}
	const SlVector4 origin = SlVec(g_SlVector4_Zero);
	created->Attach(parent, origin);
	created->m_segmentLength = width * 0.5f;
	created->m_trailParam3C = kTrailQuarter;
	created->m_colour = SlColourStatic<SlColourRGBA>::GREEN.m_packed;
	created->m_trailParam30 = kTrailQuarter;
	trail = instanced;
	trail->m_fadeTime = kTrailFadeTime;
	trail.Get()->SetMaterial(material);
	trail.Get()->SetTexture(texture);
	trail->m_mode = 2;
	trail.Get()->Start(kTrailQuarter);
}

GameEffectAnimation* WeaponAnim_UFO::CreateAnimEffect(Racer* racer, unsigned int, unsigned int mode)
{
	if (racer == 0)
	{
		return 0;
	}
	// looked up once (only the column is used here)
	static const unsigned int ufoHash = SlStringIdHash<4>::Calc("UFO", kFnvOffsetBasis);   // the "UFO" asset column
	static const unsigned int ufoLightsHash = SlStringIdHash<9>::Calc("UFOLight", kFnvOffsetBasis);
	static const unsigned int ufoRingsHash = SlStringIdHash<9>::Calc("UFORings", kFnvOffsetBasis);
	static const unsigned int ufoCarAppearHash = SlStringIdHash<13>::Calc("UFOCarAppear", kFnvOffsetBasis);
	static const unsigned int ufoCarDissapearHash = SlStringIdHash<16>::Calc("UFOCarDisappear", kFnvOffsetBasis);
	(void)ufoLightsHash;
	(void)ufoRingsHash;
	(void)ufoCarAppearHash;
	(void)ufoCarDissapearHash;
	m_mode = static_cast<int>(mode);
	GameEffectAnimation* const animation = CreateAnim(GetModelDefinitionUid(racer, ufoHash));
	if (animation == 0 || m_pOwner == 0)
	{
		return animation;
	}
	SeInstanceTransformNode* const model = animation->m_pRoot;
	const float life = m_pOwner->m_age * 2.0f;
	WeaponHelpers::CreateParticleSystem(m_pTrailSystem, GameEffectHash_UFOCharge_01,
		SePtr<SeInstanceNode>(model), life);
	if (m_pTrailSystem != 0 && m_pTrailSystem->IsValid() != 0)
	{
		m_pTrailSystem->SetSystemActive(m_pTrailSystem->GetSystem()->Get(), false);
	}
	SeInstanceTransformNode* const beamModel = animation->m_pRoot;
	const float beamLife = m_pOwner->m_age * 2.0f;
	WeaponHelpers::CreateParticleSystem(m_pBeamSystem, GameEffectHash_UFOLight_01,
		SePtr<SeInstanceNode>(beamModel), beamLife);
	if (m_pBeamSystem != 0 && m_pBeamSystem->IsValid() != 0)
	{
		m_pBeamSystem->SetSystemActive(m_pBeamSystem->GetSystem()->Get(), false);
	}
	SeGraphNode* const node = animation->m_pRoot;
	if (node == 0)
	{
		return animation;
	}
	if (m_pNode == 0)
	{
		const SePtr<SeGraphNode > locator(node->FindNodeByName("se_locator_ufo_trail").Get());
		SeGraphNode* const found = locator.Get();
		if (found != 0 && found->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
		{
			SetupVapourTrail(static_cast<SeInstanceTransformNode*>(found), "materials/genericfx/slipstream_constant.dae:slipstream_constant.material",
				"assets/default/genericfx/sourceimages/homingtrail_a_diff.tga.texture",
				m_pNode, kVapourTrailWidth);
		}
	}
	animation->m_pRoot->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return animation;
}

void WeaponAnim_UFO::Update(GameEffectAnimation* animation, float dt)
{
	const float beamTime = m_beamTime - dt;
	m_beamTime = beamTime;
	if (animation != 0)
	{
		SeInstanceTransformNode* const node = animation->m_pRoot;
		if (node != 0 && beamTime < 0.0f)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
	if (m_beamTime < 0.0f)
	{
		return;
	}
	UpdateNavTracker(dt);
	UpdateTargetPoint();
	UpdateStates();
	UpdateRacingLineOffset(dt);
	UpdateSteering(dt);
	UpdateOrientation();
	UpdateVelocity(dt);
	UpdatePosition(dt);
	UpdateAnimStates(animation, dt);
	UpdateModelTransform(animation, dt);
}

// the entry the weapon object calls each frame
void WeaponAnim_UFO::UpdateAnim(GameEffectAnimation* animation, float dt)
{
	Update(animation, dt);
}

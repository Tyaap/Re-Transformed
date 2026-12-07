// The driving animation of a vehicle driver. Six streams are looked up by hash at OnEnter:
// [0] base loop     [1] speed loop (played looped, weighted by how slow the vehicle is)
// [2] steer left    [3] steer right      [4] lean left    [5] lean right
// UpdateAnimLoop blends their weights every frame from the owner's steering, speed and brake
// values (the owner at AnimationState: its lean target, brake, steer and speed, and bit 0
// "disabled" of its flag word). m_phase is 0 while driving, 1 while fading out
// (m_exitTimer counts the 0.2 s down, UpdateExitState finishes the state) and 2 when stopped.
// Identifiers that are not from the matched symbols are
// descriptive guesses: the members named in w31.overrides.csv, the kOwner_* offsets, kStreamHash*
// (the names behind the hashes are not known), the stream roles above (read from how the
// weights are driven), kFadeTime, g_GameConfig.m_pEvent (read for its first word, a hash of the
// game mode, only), HASH_ApprovalsViewer (0x1D31179F = SumoHash("ApprovalsViewer")) and
// g_NoLeanWeights (never written in the code seen). The return of OnEnter is a loop counter that
// ends at 1; it is written as `return 1`.
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size
// (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationControllerStream.h"
#include "AnimationStateDrive.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GameConfig.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "AnimSequenceManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

inline GenHashTable_AnimationHashes AnimationHash(unsigned int value)
{
	const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(value);
	return hash;
}

namespace
{
	enum {
		kStream_Base = 0, kStream_Speed = 1, kStream_SteerLeft = 2, kStream_SteerRight = 3,
		kStream_LeanLeft = 4, kStream_LeanRight = 5, kStreamCount = 6
	};

	float kFadeTime = 0.2f;                         // 0x00BABD14 (writable data in the original)
}

AnimationStateDrive::AnimationStateDrive(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_lean = 0.0f;
	m_brakeBlend = 0.0f;
	m_phase = AnimationStateDrivePhase_Driving;
	m_steerBlend = 0.0f;
	m_bScaleSpeed = 0;
	m_baseWeight = 1.0f;
	m_speedBlend = 0.0f;
	m_fMaxAnimSpeed = 2.0f;
	m_fMinAnimSpeed = 0.0f;
	m_fMaxSpeed = 30.0f;
	m_fMinSpeed = 0.0f;
}

bool AnimationStateDrive::HasStopped() const
{
	return m_phase == AnimationStateDrivePhase_Stopped;
}

int AnimationStateDrive::OnEnter()
{
	AnimationState::OnEnter();

	m_lean = 0.0f;
	m_brakeBlend = 0.0f;
	m_steerBlend = 0.0f;
	m_phase = AnimationStateDrivePhase_Driving;
	m_exitTimer = 1.0f;

	m_streams[kStream_Base] = GetMyStream(AnimationHash(HASH_Anim_Drive));
	m_streams[kStream_Speed] = GetMyStream(AnimationHash(HASH_Anim_Startline_Idle));
	m_streams[kStream_SteerLeft] = GetMyStream(AnimationHash(HASH_Anim_Drive_DriftRight));
	m_streams[kStream_SteerRight] = GetMyStream(AnimationHash(HASH_Anim_Drive_DriftLeft));
	m_streams[kStream_LeanLeft] = GetMyStream(AnimationHash(HASH_Anim_Drive_SteerLeft));
	m_streams[kStream_LeanRight] = GetMyStream(AnimationHash(HASH_Anim_Drive_SteerRight));

	if (m_numStreams > 0)
	{
		// the vehicle is standing still (or there is no owner): the speed loop starts at full weight
		bool standing;
		if (m_pParams == 0 || m_pParams->m_current.m_speed != 0.0f)
		{
			standing = false;
		}
		else
		{
			standing = true;
		}

		if (m_streams[kStream_Base] != 0)
		{
			m_streams[kStream_Base]->Trigger(1.0f, false);
			m_streams[kStream_Base]->SetAnimWeight(standing ? 0.0f : 1.0f);
		}
		if (m_streams[kStream_Speed] != 0)
		{
			m_streams[kStream_Speed]->Trigger(1.0f, true);
			m_streams[kStream_Speed]->SetAnimWeight(standing ? 1.0f : 0.0f);
		}
		for (int i = kStream_SteerLeft; i < kStreamCount; ++i)
		{
			if (m_streams[i] != 0)
			{
				m_streams[i]->Trigger(1.0f, false);
				m_streams[i]->SetAnimWeight(0.0f);
			}
		}
		return 1;
	}
	return 0;
}

void AnimationStateDrive::OnLosePriority()
{
	if (g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer)
	{
		// leaves at once in this game mode
		m_exitTimer = 0.0f;
		UpdateExitState(1.0f);
		return;
	}
	if (m_phase == AnimationStateDrivePhase_Driving)
	{
		m_phase = AnimationStateDrivePhase_Exiting;
		m_exitTimer = kFadeTime;
	}
}

void AnimationStateDrive::OnRestorePriority()
{
	OnEnter();
}

// weightScale fades the whole blend (1.0 while driving, falling to 0 while exiting)
void AnimationStateDrive::UpdateAnimLoop(float deltaTime, float weightScale)
{
	if (m_pParams == 0)
	{
		return;
	}

	float leanTarget = m_pParams->m_current.m_steer;
	float speed = m_pParams->m_current.m_speed;
	float steer = -m_pParams->m_current.m_driftDirection;
	if ((m_pParams->m_flags & 1) != 0)
	{
		leanTarget = 0.0f;
		steer = 0.0f;
		speed = 0.0f;
	}

	// the lean follows its target with a speed that grows with the square of the distance
	float difference = leanTarget - m_lean;
	float direction;
	if (difference < -0.5f)
	{
		difference = -0.5f;
		direction = -1.0f;
	}
	else if (difference > 0.5f)
	{
		difference = 0.5f;
		direction = 1.0f;
	}
	else
	{
		direction = difference < 0.0f ? -1.0f : 1.0f;
	}
	const float lean = direction * deltaTime * difference * difference * 20.0f + m_lean;
	m_lean = lean < -1.0f ? -1.0f : (lean > 1.0f ? 1.0f : lean);

	if (m_streams[kStream_SteerLeft] == 0 || m_streams[kStream_SteerRight] == 0)
	{
		m_brakeBlend = 0.0f;
	}
	else
	{
		const float driftTime = m_pParams->m_current.m_driftTime;
		const float brake = driftTime < 0.0f ? 0.0f : (driftTime > 0.25f ? 0.25f : driftTime);
		const float brakeBlend = (brake * 4.0f - m_brakeBlend) * 15.0f * deltaTime + m_brakeBlend;
		m_brakeBlend = brakeBlend < 0.0f ? 0.0f : (brakeBlend > 1.0f ? 1.0f : brakeBlend);
	}

	if (m_streams[kStream_Speed] == 0)
	{
		m_speedBlend = 0.0f;
	}
	else
	{
		const float ratio = (speed < 0.0f ? 0.0f : (speed > 10.0f ? 10.0f : speed)) / 10.0f;
		const float slowness = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
		const float speedBlend = ((1.0f - slowness) - m_speedBlend) * 30.0f * deltaTime + m_speedBlend;
		m_speedBlend = speedBlend < 0.0f ? 0.0f : (speedBlend > 1.0f ? 1.0f : speedBlend);
		m_streams[kStream_Speed]->SetAnimWeight(m_speedBlend);
	}

	float animSpeed = 1.0f;
	if (m_bScaleSpeed != 0)
	{
		const float low = m_fMinSpeed;
		const float high = m_fMaxSpeed;
		speed = speed < low ? low : (speed > high ? high : speed);
		animSpeed = (m_fMaxAnimSpeed - m_fMinAnimSpeed) * ((speed - low) / (high - low)) + m_fMinAnimSpeed;
	}

	if (m_streams[kStream_Base] != 0)
	{
		m_baseWeight = 1.0f - m_speedBlend;
		m_streams[kStream_Base]->SetAnimWeight(m_baseWeight);
		m_streams[kStream_Base]->SetAnimSpeed(animSpeed);
	}

	if (m_streams[kStream_SteerLeft] != 0 && m_streams[kStream_SteerRight] != 0)
	{
		const float steerBlend = (steer - m_steerBlend) * 15.0f * deltaTime + m_steerBlend;
		m_steerBlend = steerBlend < -1.0f ? -1.0f : (steerBlend > 1.0f ? 1.0f : steerBlend);

		float rightWeight;
		if (m_steerBlend >= 0.0f)
		{
			m_streams[kStream_SteerLeft]->SetAnimWeight(weightScale * 0.0f);
			rightWeight = m_steerBlend * weightScale;
		}
		else
		{
			m_streams[kStream_SteerLeft]->SetAnimWeight(weightScale * (m_steerBlend < 0.0f ? -m_steerBlend : m_steerBlend));
			rightWeight = weightScale * 0.0f;
		}
		m_streams[kStream_SteerRight]->SetAnimWeight(rightWeight);
		m_streams[kStream_SteerLeft]->SetAnimSpeed(animSpeed);
		m_streams[kStream_SteerRight]->SetAnimSpeed(animSpeed);
	}

	if (m_streams[kStream_LeanLeft] != 0 && m_streams[kStream_LeanRight] != 0)
	{
		float available = 1.0f - m_brakeBlend;
		if (available < 0.0f)
		{
			available = 0.0f;
		}
		if (g_AnimSequence.m_entered != 0)
		{
			available = 0.0f;
		}

		if (m_lean < 0.0f)
		{
			m_streams[kStream_LeanLeft]->SetAnimWeight(0.0f);
			m_streams[kStream_LeanRight]->SetAnimWeight(-m_lean * available * weightScale);
		}
		else if (m_lean > 0.0f)
		{
			m_streams[kStream_LeanLeft]->SetAnimWeight(available * m_lean * weightScale);
			m_streams[kStream_LeanRight]->SetAnimWeight(0.0f);
		}
		else
		{
			m_streams[kStream_LeanLeft]->SetAnimWeight(0.0f);
			m_streams[kStream_LeanRight]->SetAnimWeight(0.0f);
		}
	}
}

// true when the state has finished fading out and has been stopped
bool AnimationStateDrive::UpdateExitState(float deltaTime)
{
	m_exitTimer -= deltaTime;
	if (!(m_exitTimer < 0.0f))
	{
		UpdateAnimLoop(deltaTime, m_exitTimer / kFadeTime);
		return false;
	}

	m_lean = 0.0f;
	m_brakeBlend = 0.0f;
	m_steerBlend = 0.0f;

	if (m_numStreams > 0)
	{
		if (m_streams[kStream_Base] != 0)
		{
			m_streams[kStream_Base]->SetAnimWeight(1.0f);
			m_streams[kStream_Base]->Stop();
		}
		for (int i = kStream_Speed; i < kStreamCount; ++i)
		{
			if (m_streams[i] != 0)
			{
				m_streams[i]->SetAnimWeight(0.0f);
				m_streams[i]->Stop();
			}
		}
	}

	m_phase = AnimationStateDrivePhase_Stopped;
	return true;
}

bool AnimationStateDrive::UpdateAnimWeights(float deltaTime)
{
	if (m_numStreams == 0)
	{
		return false;
	}

	switch (m_phase)
	{
	case AnimationStateDrivePhase_Stopped:
		return false;
	case AnimationStateDrivePhase_Exiting:
		if (UpdateExitState(deltaTime) != 0)
		{
			m_phase = AnimationStateDrivePhase_Stopped;
			return true;
		}
		break;
	case AnimationStateDrivePhase_Driving:
		UpdateAnimLoop(deltaTime, 1.0f);
		break;
	}
	return true;
}

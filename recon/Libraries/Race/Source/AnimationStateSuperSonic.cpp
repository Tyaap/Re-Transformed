// Identifiers that are not from the matched symbols
// (locals, m_timeInState, the k* constants and the helper functions in the anonymous
// namespace) are descriptive guesses.
// GenHashTable_AnimationHashes is only forward declared in Types.h; this file gives it a local stand-in definition of that size (one 32-bit hash) to be able to define the constructor. Remove it once the real definition exists.
#include "AnimationControllerStream.h"
#include "AnimationStateSuperSonic.h"
#include "Driver.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kQueueTime = 0.05f;
	const float kMaxUpdateTime = 0.5f;      // the base update stops being called after this long
	const float kStreamAnimSpeed = 2.0f;
}

AnimationStateSuperSonic::AnimationStateSuperSonic(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
	m_timeInState = 0.0f;
}

float AnimationStateSuperSonic::GetQueueTime()
{
	return kQueueTime;
}

int AnimationStateSuperSonic::SelectAnimToPlay()
{
	return HASH_Anim_Happy_04;
}

bool AnimationStateSuperSonic::UpdateAnimWeights(float dt)
{
	m_timeInState += dt;
	if (m_timeInState > kMaxUpdateTime)
	{
		return false;
	}
	return AnimationStateSelector::UpdateAnimWeights(dt);
}

int AnimationStateSuperSonic::OnEnter()
{
	m_timeInState = 0.0f;
	const int result = AnimationStateSelector::OnEnter();

	for (int i = 0; i < m_numStreams; i++)
	{
		if (m_streamList[i] != 0)
		{
			m_streamList[i]->SetAnimSpeed(kStreamAnimSpeed);
		}
	}
	return result;
}

void AnimationStateSuperSonic::OnExit()
{
	for (int i = 0; i < m_numStreams; i++)
	{
		OnStopStream(i);
		if (m_streamList[i] != 0)
		{
			m_streamList[i]->StopTrigger();
		}
	}

	RacerAnimParams* const params = m_pParams;
	if (params != 0 && params->m_pRacer != 0)
	{
		params->m_pRacer->m_pendingAllStarAnim = 0;
		Driver* const driver = params->m_pRacer->m_pDriver;
		if (driver != 0)
		{
			driver->Disable(1, 1);
		}
	}
}

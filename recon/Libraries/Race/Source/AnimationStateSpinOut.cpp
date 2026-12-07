#include "AnimationControllerStream.h"
#include "AnimationStateSpinOut.h"
#include "RacerAnimParams.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kMaxSpins = 3;
	const float kSwitchAnimSpeed = 2.0f;
}

AnimationStateSpinOut::AnimationStateSpinOut(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_phase = AnimationStateSpinOutPhase_None;
	m_spinsLeft = 0;
	m_spinCount = 0;
	m_unknown58 = 1;
	m_nextStream = 1;
	m_nextPhase = AnimationStateSpinOutPhase_Loop;
}

void AnimationStateSpinOut::IncreaseSpins()
{
	if (m_spinCount < kMaxSpins)
	{
		++m_spinsLeft;
		++m_spinCount;
	}
}

int AnimationStateSpinOut::OnEnter()
{
	AnimationState::OnEnter();

	const RacerAnimParams* const params = m_pParams;
	m_phase = AnimationStateSpinOutPhase_None;
	unsigned int spins = static_cast<unsigned int>(params->m_current.m_spinType);
	if (spins <= 1)
	{
		spins = 1;
	}
	m_spinsLeft = spins;
	m_spinCount = spins;
	m_nextStream = 1;
	m_nextPhase = AnimationStateSpinOutPhase_Loop;

	if (params->m_current.m_spinDirection == 0)
	{
		if (spins == 2)
		{
			m_nextStream = 3;
		}
		else if (spins == 3)
		{
			m_nextStream = 0;
		}
	}
	else
	{
		m_nextStream = 0;
	}

	if (m_nextStream < static_cast<unsigned int>(m_numStreams) && m_streamList[m_nextStream] != 0)
	{
		OnTriggerStream(static_cast<int>(m_nextStream));
		m_streamList[m_nextStream]->Trigger(1.0f, false);
		m_streamList[m_nextStream]->SetAnimWeight(1.0f);

		if (params->m_current.m_spinDirection == 0)
		{
			m_phase = AnimationStateSpinOutPhase_First;
			if (m_spinsLeft == 2)
			{
				m_phase = AnimationStateSpinOutPhase_Second;
			}
			else if (m_spinsLeft == 3)
			{
				m_phase = AnimationStateSpinOutPhase_Loop;
			}
		}
		else
		{
			m_phase = AnimationStateSpinOutPhase_Loop;
		}
	}
	return 1;
}

void AnimationStateSpinOut::OnExit()
{
	for (int i = 0; i < m_numStreams; ++i)
	{
		OnStopStream(i);
		if (m_streamList[static_cast<unsigned int>(i)] != 0)
		{
			m_streamList[static_cast<unsigned int>(i)]->StopTrigger();
			m_streamList[static_cast<unsigned int>(i)]->SetAnimWeight(0.0f);
		}
	}
	m_phase = AnimationStateSpinOutPhase_None;
}

void AnimationStateSpinOut::OnLosePriority()
{
	m_phase = AnimationStateSpinOutPhase_None;
	for (int i = 0; i < m_numStreams; ++i)
	{
		if (m_streamList[static_cast<unsigned int>(i)] != 0)
		{
			m_streamList[static_cast<unsigned int>(i)]->StopTrigger();
			m_streamList[static_cast<unsigned int>(i)]->SetAnimWeight(0.0f);
		}
	}
}

// Speeds up stream `fromStream` and arranges to continue with `toStream` and then phase `phase`.
void AnimationStateSpinOut::SwitchAnim(unsigned int fromStream, unsigned int toStream, AnimationStateSpinOutPhase phase)
{
	if (toStream < static_cast<unsigned int>(m_numStreams) && fromStream < static_cast<unsigned int>(m_numStreams))
	{
		m_switchStream = fromStream;
		m_nextStream = toStream;
		if (m_streamList[fromStream] != 0)
		{
			m_streamList[fromStream]->SetAnimSpeed(kSwitchAnimSpeed);
		}
		m_nextPhase = phase;
	}
}

bool AnimationStateSpinOut::UpdateAnimWeights(float deltaTime)
{
	// the params read once: the recover phase result tests the pointer taken here
	const RacerAnimParams* const params = m_pParams;
	if (params == 0)
	{
		return false;
	}

	const unsigned int requested = static_cast<unsigned int>(params->m_current.m_spinType);

	switch (m_phase)
	{
	case AnimationStateSpinOutPhase_First:
		if (requested == 2)
		{
			SwitchAnim(1, 3, AnimationStateSpinOutPhase_Second);
			m_spinsLeft = 2;
		}
		else if (requested == 3)
		{
			SwitchAnim(1, 0, AnimationStateSpinOutPhase_Loop);
			m_spinsLeft = 3;
		}
		if (m_streamList[1] != 0 && !m_streamList[1]->IsPlaying())
		{
			if (m_spinsLeft < 2)
			{
				m_streamList[1]->StopTrigger();
				m_streamList[1]->SetAnimWeight(0.0f);
				return false;
			}
			m_streamList[1]->StopTrigger();
			m_streamList[1]->SetAnimWeight(0.0f);
			if (m_streamList[m_nextStream] != 0)
			{
				m_streamList[m_nextStream]->Trigger(1.0f, false);
				m_streamList[m_nextStream]->SetAnimWeight(1.0f);
			}
			m_phase = m_nextPhase;
			return true;
		}
		break;

	case AnimationStateSpinOutPhase_Second:
		if (requested == 3)
		{
			SwitchAnim(3, 0, AnimationStateSpinOutPhase_Loop);
			m_spinsLeft = 3;
		}
		if (m_streamList[3] != 0 && !m_streamList[3]->IsPlaying())
		{
			m_streamList[3]->StopTrigger();
			m_streamList[3]->SetAnimWeight(0.0f);
			return false;
		}
		break;

	case AnimationStateSpinOutPhase_Loop:
		if (m_streamList[0] != 0 && !m_streamList[0]->IsPlaying())
		{
			--m_spinsLeft;
			if (m_spinsLeft == 0)
			{
				m_streamList[0]->StopTrigger();
				m_streamList[0]->SetAnimWeight(0.0f);
				if (m_streamList[1] != 0)
				{
					m_streamList[1]->Trigger(1.0f, false);
					m_streamList[1]->SetAnimWeight(1.0f);
				}
				m_phase = AnimationStateSpinOutPhase_Recover;
				return true;
			}
			m_streamList[0]->Trigger(1.0f, false);
			m_streamList[0]->SetAnimWeight(1.0f);
			return true;
		}
		break;

	case AnimationStateSpinOutPhase_Recover:
		if (m_spinsLeft != 0)
		{
			if (m_streamList[1] != 0 && m_streamList[0] != 0)
			{
				m_streamList[1]->StopTrigger();
				m_streamList[1]->SetAnimWeight(0.0f);
				m_streamList[0]->Trigger(1.0f, false);
				m_streamList[0]->SetAnimWeight(1.0f);
			}
			m_phase = AnimationStateSpinOutPhase_Loop;
			return true;
		}
		if (m_streamList[1] != 0 && !m_streamList[1]->IsPlaying())
		{
			m_streamList[1]->StopTrigger();
			m_streamList[1]->SetAnimWeight(0.0f);
			return ((params->m_request.m_all >> 16) & 3) != 0;
		}
		break;
	}

	return true;
}

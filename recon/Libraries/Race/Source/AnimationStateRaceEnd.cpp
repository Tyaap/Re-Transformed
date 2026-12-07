// RaceEnd plays stream 0 until it stops or has looped once, then stream 1 (m_phase 1, then 2).
// RaceEndLose plays a loser animation; every so often (m_nextChangeTime, then a probability that
// grows by 0.4% per update) it switches to a randomly chosen stream, favouring the first four of
// a longer list, and goes back to the base stream (index 0) between them.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_phase and m_nextChangeTime (named in w31.overrides.csv),
// g_RaceEndLoseAnimHashes, kLoseTable* and the other k* constants, the
// helper functions and all locals. The table holds 14 animation hashes; the
// table OnEnter sets is its last five entries.
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationControllerStream.h"
#include "AnimationStateRaceEnd.h"
#include "AnimationStateRaceEndApplause.h"
#include "AnimationStateRaceEndLose.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"

// 0x00B6957C, state of the "draw" random number generator (xorshift 13/17/5)
#include "SuMTRand.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x00BAB2B0
GenHashTable_AnimationHashes g_RaceEndLoseAnimHashes[14] = {
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_01),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_02),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_03),
	static_cast<GenHashTable_AnimationHashes>(0xA99C2DBCu),    // FNV "(root)"
	static_cast<GenHashTable_AnimationHashes>(0x97F6E8C2u),    // FNV "(none)"
	static_cast<GenHashTable_AnimationHashes>(0x90347E14u),    // FNV "Model"
	static_cast<GenHashTable_AnimationHashes>(0xC05ACEE9u),    // FNV "Locator"
	static_cast<GenHashTable_AnimationHashes>(0x348694E2),    // FNV "Common"
	static_cast<GenHashTable_AnimationHashes>(0x217BE71A),    // FNV "Main"
	static_cast<GenHashTable_AnimationHashes>(0x97F6E8C2u),    // FNV "(none)"
	static_cast<GenHashTable_AnimationHashes>(0xA5A694),
	static_cast<GenHashTable_AnimationHashes>(0),
	static_cast<GenHashTable_AnimationHashes>(0x56413F2E)
};              // 0x00BAB2B0

namespace
{
	const int kNoStream = -1;

	const int kLoseTableCount = 14;
	const int kLoseEnterTableFirst = 9;     // 0x00BAB2D4 is entry 9 of the table
	const int kLoseEnterTableCount = 5;

	const float kProbabilityStart = 0.1f;
	const float kProbabilityAfterChange = 0.05f;
	const float kProbabilityGrowth = 1.004f;
	const float kFirstChangeMin = 5.0f;
	const float kFirstChangeMax = 15.0f;
	const int kFavouredStreams = 4;     // streams 0..3 are favoured in a long list
	const int kLongListSize = 10;
	const int kLastRerolledStream = 8;  // streams 4..8 are rolled again in a long list
}

// AnimationStateRaceEnd

AnimationStateRaceEnd::AnimationStateRaceEnd(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_phase = AnimationStateRaceEndPhase_None;
}

// AnimationStateRaceEndApplause

AnimationStateRaceEndApplause::AnimationStateRaceEndApplause(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateRaceEnd(stateHash, name)
{
}

// AnimationStateRaceEndLose

AnimationStateRaceEndLose::AnimationStateRaceEndLose(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_Random)
{
	m_nextChangeTime = 0.0f;
	m_10 = 1;
	SetAnimTable(g_RaceEndLoseAnimHashes, kLoseTableCount);
}

int AnimationStateRaceEnd::OnEnter()
{
	AnimationState::OnEnter();

	m_phase = AnimationStateRaceEndPhase_First;
	if (m_numStreams > 0)
	{
		OnTriggerStream(0);
		m_streamList[0]->Trigger(1.0f, false);
		m_streamList[0]->SetAnimWeight(1.0f);
	}
	return 1;
}

void AnimationStateRaceEnd::OnExit()
{
	for (int i = 0; i < m_numStreams; ++i)
	{
		OnStopStream(i);
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
	m_phase = AnimationStateRaceEndPhase_None;
}

void AnimationStateRaceEnd::OnLosePriority()
{
	m_phase = AnimationStateRaceEndPhase_None;
	for (int i = 0; i < m_numStreams; ++i)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
}

// always true: the state is left by its owner
bool AnimationStateRaceEnd::UpdateAnimWeights(float deltaTime)
{
	if (m_pParams != 0 && m_phase == AnimationStateRaceEndPhase_First)
	{
		AnimationControllerStream* const first = m_streamList[0];
		const SeInstanceAnimationStreamNode* const node = first->m_pStreamNode.Get();
		if (!first->IsPlaying() || (node != 0 && node->m_playing != 0 && node->m_reachedEnd != 0))
		{
			first->StopTrigger();
			m_streamList[0]->SetAnimWeight(0.0f);
			m_streamList[1]->Trigger(1.0f, false);
			m_streamList[1]->SetAnimWeight(1.0f);
			m_phase = AnimationStateRaceEndPhase_Second;
		}
	}
	return true;
}

int AnimationStateRaceEndLose::OnEnter()
{
	m_variantProbability = 1.0f;
	SetAnimTable(&g_RaceEndLoseAnimHashes[kLoseEnterTableFirst], kLoseEnterTableCount);
	AnimationState::OnEnter();
	m_variantProbability = kProbabilityStart;
	m_nextChangeTime = RandDraw.genrand_f32(kFirstChangeMin, kFirstChangeMax);
	return AnimationStateSelector::OnEnter();
}

bool AnimationStateRaceEndLose::UpdateAnimWeights(float deltaTime)
{
	if (m_currentStream >= 0)
	{
		SetAnimTable(g_RaceEndLoseAnimHashes, kLoseTableCount);

		const unsigned int current = static_cast<unsigned int>(m_currentStream);
		if (!m_streamList[current]->IsPlaying() || current == 0)
		{
			m_nextChangeTime -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;

			if (!m_exitRequested)
			{
				unsigned int previous;
				if (m_streamList[current]->IsPlaying())
				{
					previous = current;
				}
				else
				{
					previous = 0xFFFFFFFF;
				}

				m_currentStream = 0;
				const float roll = RandDraw.genrand_f32(0.0f, 1.0f);

				if (m_nextChangeTime <= 0.0f)
				{
					if (roll <= m_variantProbability)
					{
						m_currentStream = static_cast<int>(RandDraw.genrand_u32() % m_streamList.size());
						if (m_streamList.size() > static_cast<unsigned int>(kLongListSize))
						{
							while (m_currentStream >= kFavouredStreams && m_currentStream <= kLastRerolledStream)
							{
								m_currentStream = static_cast<int>(RandDraw.genrand_u32() % m_streamList.size());
							}
						}
						m_variantProbability = kProbabilityAfterChange;
						m_nextChangeTime = RandDraw.genrand_f32(kFirstChangeMin, kFirstChangeMax);
					}
					else
					{
						m_variantProbability *= kProbabilityGrowth;
					}
				}

				if (m_currentStream >= 0 && previous != static_cast<unsigned int>(m_currentStream))
				{
					if (previous != 0xFFFFFFFF)
					{
						m_streamList[previous]->StopTrigger();
						m_streamList[previous]->SetAnimWeight(0.0f);
					}
					m_streamList[m_currentStream]->Stop();
					m_streamList[m_currentStream]->Trigger(1.0f, false);
					m_streamList[m_currentStream]->SetAnimWeight(1.0f);
				}
			}
			else
			{
				m_streamList[current]->StopTrigger();
				m_streamList[m_currentStream]->SetAnimWeight(0.0f);
				m_currentStream = kNoStream;
				return true;
			}
		}
	}
	return true;
}

bool AnimationStateRaceEndApplause::UpdateAnimWeights(float)
{
	return true;
}

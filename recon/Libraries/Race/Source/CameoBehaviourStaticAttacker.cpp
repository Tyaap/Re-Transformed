#include "Libraries/Race/Source/CameoBehaviourStaticAttacker.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SuMTRand.h"
#include <stdio.h>
#include "SeCore/Common/SeNodeBase.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourBase.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourAnimatedHazard.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_CameoStatic_IdleTimeline = Hash("Idle");                                     // 0x00C50C6C (a hash made at start-up)
unsigned int g_CameoStatic_IntroTimeline = Hash("Spawn");                                    // 0x00C50C70 (a hash made at start-up)
unsigned int g_HitHash = Hash("Hit");                                                   // 0x00C50C74

// an animated hazard that has not attacked yet
CameoBehaviourAttackerStatic::CameoBehaviourAttackerStatic()
{
	m_attackCount = 0;
}

// 0x0082C6C0: forwards to CameoBehaviourBase::OnExit (0x0087C310)
void CameoBehaviourAttackerStatic::OnExit()
{
	this->::CameoBehaviourBase::OnExit();
}

// nothing of its own to undo: the bases and members clean up.
CameoBehaviourAttackerStatic::~CameoBehaviourAttackerStatic()
{
}

void CameoBehaviourAttackerStatic::OnEnter()
{
	CameoBehaviourAnimatedHazard::OnEnter();
	for (unsigned int attack = 0; attack < 8; ++attack)
	{
		char name[32];
		sprintf_s(name, 0x20, "Attack_%d", attack);
		const unsigned int hash = Hash(name);
		const int rows = static_cast<int>(m_timeLines.size());
		for (int row = 0; row != rows; ++row)
		{
			if (m_timeLines[row].m_hash == hash)
			{
				m_attacks[m_attackCount] = hash;
				++m_attackCount;
			}
		}
	}
}

// The update of a static attacker (with its cameo object's animator set): the closest
// racers are found and, outside the states 0 and 6, a racer touching it is hit. States:
// 0 starts (every trigger gets flags 6) with the intro time line and waits for it (11, then the
// idle time line and 1); 1 attacks a racer within the activate radius with a random attack (10);
// 6 waits, with no time line playing, for the object's spawn time plus the extra time, then goes
// to 12 (object flag 4) or 0; 12 goes back to 0 once the object's flag 4 clears.
void CameoBehaviourAttackerStatic::OnUpdate()
{
	StateBase::OnUpdate();
	if (m_object->m_animator.Get() == 0)
	{
		return;
	}
	UpdateClosestRacers();
	const int state = m_hazardState;
	if (state != kState_Exploded && state != kState_Start)
	{
		CheckForCollisionWithRacer(0, 0);
	}
	switch (m_hazardState)
	{
	case kState_Start:
		for (unsigned int i = 0; i < m_triggers.GetSize(); ++i)
		{
			SeNodeBase* const node = m_triggers[i];
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		}
		PlayTimeLine(g_CameoStatic_IntroTimeline, 0, -1.0f);
		m_hazardState = kState_Intro;
		return;
	case kState_Intro:
		if (m_animation->m_playing == 0)
		{
			PlayTimeLine(g_CameoStatic_IdleTimeline, 0, -1.0f);
			m_hazardState = kState_Idle;
			return;
		}
		break;
	case kState_Idle:
		if (IsRacerWithinActivateRadius(0) != 0)
		{
			const unsigned int count = static_cast<unsigned int>(m_attackCount);
			if (count != 0)
			{
				unsigned int value = RandGame.genrand_u32();
				PlayTimeLine(m_attacks[value % count], 0, -1.0f);
			}
			m_hazardState = kState_Attacking;
			return;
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
				m_hazardState = (static_cast<unsigned char>(object->m_cameoFlags) & 4) != 0 ? kState_Waiting : kState_Start;
				return;
			}
		}
		break;
	}
	case kState_Waiting:
		if ((m_object->m_cameoFlags & 4) == 0)
		{
			m_hazardState = kState_Start;
		}
		break;
	}
}

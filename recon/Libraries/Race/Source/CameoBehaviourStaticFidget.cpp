#include "CameoBehaviourStaticFidget.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SuMTRand.h"
#include "SlCore/Common/SlDebug.h"
#include "VehicleAudioTweaks.h"
#include <new>

class Message;

namespace
{
	enum
	{
		kState_Waiting,
		kState_Idling,
		kState_IdleEnding,
		kState_Into,
		kState_Fidget,
		kState_Outof
	};
}

void CameoBehaviourStaticFidget::OnMsg(Message* message)
{
	CameoBehaviourBase::OnMsg(message);
}

// 0x0082C6C0
void CameoBehaviourStaticFidget::OnExit()
{
	CameoBehaviourBase::OnExit();
}

// an idle chosen at random and played for two to five loops (once through and ending for a cameo
// with a delay)
void CameoBehaviourStaticFidget::PlayRandomIdle()
{
	const unsigned int count = m_idles.size();
	if (count == 0)
	{
		return;
	}
	m_loops = (RandGame.genrand_u32() & 3) + 2;
	const CameoAnim* const record = &m_idles[RandGame.genrand_u32() % count];
	m_pCurrent = record;
	if (m_object->m_spawnTime > 0.0f)
	{
		PlayAnimation(record->m_animation, 0, 1.0f);
		m_state = kState_IdleEnding;
		return;
	}
	PlayAnimation(record->m_animation, 1, 1.0f);
	m_state = kState_Idling;
}

// a fidget chosen at random: its way in first when it has one
void CameoBehaviourStaticFidget::PlayRandomFidget()
{
	const unsigned int count = m_fidgets.size();
	if (count == 0)
	{
		return;
	}
	const CameoAnim* const record = &m_fidgets[RandGame.genrand_u32() % count];
	m_pCurrent = record;
	if (record->m_into != -1)
	{
		PlayAnimation(record->m_into, 0, 1.0f);
		m_state = kState_Into;
		return;
	}
	PlayAnimation(record->m_animation, 0, 1.0f);
	m_state = kState_Fidget;
	m_loops = 0;
}

void CameoBehaviourStaticFidget::OnUpdate()
{
	StateBase::OnUpdate();
	if (m_object->m_spawnTime <= 0.0f && m_visibilityDone != 0)
	{
		UpdateClosestRacers();
		UpdateVisibility(122500.0f);
		UpdateFacePlayer();
	}
	const SeInstanceAnimationStreamNode* const playing = m_animation.Get();
	switch (m_state)
	{
	case kState_Waiting:
		m_timer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_timer < 0.0f)
		{
			if (m_idles.size() == 0)
			{
				PlayRandomFidget();
				return;
			}
			PlayRandomIdle();
			return;
		}
		break;
	case kState_Idling:
		if (playing != 0 && m_loops <= playing->m_loopCount && playing->m_reachedEnd != 0)
		{
			if (m_fidgets.size() != 0)
			{
				PlayRandomFidget();
				return;
			}
			PlayRandomIdle();
			return;
		}
		break;
	case kState_IdleEnding:
		if (playing != 0 && playing->m_playing == 0)
		{
			m_timer = RandGame.genrand_f32(0.0f, m_object->m_spawnTime);
			m_state = kState_Waiting;
			return;
		}
		break;
	case kState_Into:
		if (playing != 0 && playing->m_playing == 0)
		{
			m_loops = (RandGame.genrand_u32() & 1) + 1;
			PlayAnimation(m_pCurrent->m_animation, 1, 1.0f);
			m_state = kState_Fidget;
			return;
		}
		break;
	case kState_Fidget:
		if (playing != 0 && ((playing->m_playing == 0 && m_loops == 0) || (m_loops <= playing->m_loopCount && playing->m_reachedEnd != 0)))
		{
			const int outof = m_pCurrent->m_outof;
			if (outof != -1)
			{
				PlayAnimation(outof, 0, 1.0f);
				m_state = kState_Outof;
				return;
			}
			PlayRandomIdle();
			return;
		}
		break;
	case kState_Outof:
		if (playing == 0 || playing->m_playing == 0)
		{
			PlayRandomIdle();
			return;
		}
		break;
	}
}

CameoBehaviourStaticFidget::CameoBehaviourStaticFidget()
{
}

CameoBehaviourStaticFidget::~CameoBehaviourStaticFidget()
{
}

void CameoBehaviourStaticFidget::OnEnter()
{
	CameoBehaviourBase::OnEnter();
	m_idles.clear();
	m_fidgets.clear();
	const CameoObjectInstanceNode* const object = m_object.Get();
	const unsigned int streams = object->m_animations.GetSize();
	for (unsigned int i = 0; i != streams; ++i)
	{
		SeInstanceAnimationStreamNode* const stream = object->m_animations[i];
		if ((stream->m_editFlags & SeNodeBaseFlag_Enabled) == 0)
		{
			continue;
		}
		SlStringT<char> tag(stream->GetTag());
		SePtr<SeInstanceAnimationStreamNode> animation;
		animation = SePtr<SeInstanceAnimationStreamNode>(object->m_animations[i]);
		if (animation.Get()->GetLength() == 0.0f)
		{
			continue;
		}
		tag.SetChopBeforeLast('|', 1);
		CameoAnim record = { -1, static_cast<int>(i), -1 };
		if (tag.FindFirst("idle") != -1)
		{
			m_idles.push_back(record);
			continue;
		}
		if (tag.FindFirst("outof_") != -1 || tag.FindFirst("into_") != -1)
		{
			continue;
		}
		SlStringT<char> into("into_");
		SlStringT<char> outof("outof_");
		SlStringT<char>::IntConcat(into, tag.m_pData, tag.m_uLength);
		SlStringT<char>::IntConcat(outof, tag.m_pData, tag.m_uLength);
		for (unsigned int j = 0; j != streams; ++j)
		{
			const SlStringT<char> name(object->m_animations[j]->GetName());
			if (name.FindFirst(into) != -1)
			{
				record.m_into = static_cast<int>(j);
			}
			if (name.FindFirst(outof) != -1)
			{
				record.m_outof = static_cast<int>(j);
			}
		}
		m_fidgets.push_back(record);
	}
	m_timer = 0.0f;
	const bool haveIdles = m_idles.size() != 0;
	const bool haveFidgets = m_fidgets.size() != 0;
	if (haveIdles && haveFidgets)
	{
		if ((RandGame.genrand_u32() & 1) != 0 || m_object->m_spawnTime > 0.0f)
		{
			PlayRandomIdle();
		}
		else
		{
			PlayRandomFidget();
		}
	}
	else if (haveIdles)
	{
		PlayRandomIdle();
	}
	else if (haveFidgets)
	{
		PlayRandomFidget();
	}
	else
	{
		SlDebugPrintfNoLevel("\n CameoBehaviourStaticFidget.cpp, %s has no enabled Idle or Fidget animation so will be static \n", m_object->GetName());
	}
	// the animation playing starts at a random point in its first half
	SeInstanceAnimationStreamNode* const playing = m_animation.Get();
	if (playing != 0)
	{
		const float length = playing->GetLength();
		playing->m_time = RandGame.genrand_f32(0.0f, length * 0.5f);
	}
	m_visibilityDone = 0;
}

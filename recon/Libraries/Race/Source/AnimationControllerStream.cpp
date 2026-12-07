#include "AnimStateInfo.h"
#include "AnimationControllerStream.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"

void AnimationControllerStream::SetAnimWeight(float weight)
{
	if (m_pStreamNode != 0)
	{
		if (weight < 0.0f)
		{
			weight = 0.0f;
		}
		else if (weight > 1.0f)
		{
			weight = 1.0f;
		}
		m_pStreamNode->m_weight = weight;
	}
}

void AnimationControllerStream::SetAnimLooped(unsigned int looped)
{
	if (m_pStreamNode != 0)
	{
		m_pStreamNode->m_playLooped = looped;
	}
}

void AnimationControllerStream::SetAnimSpeed(float speed)
{
	if (m_pStreamNode != 0)
	{
		m_pStreamNode->m_speed = speed;
	}
}

float AnimationControllerStream::GetAnimWeight() const
{
	if (m_pStreamNode == 0)
	{
		return 0.0f;
	}
	return m_pStreamNode->m_weight;
}

void AnimationControllerStream::Trigger(float speed, bool forceLoop)
{
	if (m_pStreamNode != 0)
	{
		SetAnimSpeed(speed);
		SetAnimLooped((m_looping != 0 || forceLoop));
		SetAnimWeight(1.0f);
		m_pStreamNode->OnTrigger();
		m_time = 0.0f;
	}
}

void AnimationControllerStream::StopTrigger()
{
	if (m_pStreamNode != 0)
	{
		m_pStreamNode->m_weight = 0.0f;
		m_pStreamNode->OnStopTrigger();
	}
}

void AnimationControllerStream::Stop()
{
	if (m_pStreamNode != 0)
	{
		m_pStreamNode->Stop();
	}
}

void AnimationControllerStream::Reset()
{
	if (m_pStreamNode != 0)
	{
		Stop();
		StopTrigger();
		SetAnimWeight(0.0f);
		SetAnimSpeed(1.0f);
		m_unknown20 = 0.0f;
		m_unknown24 = 0;
		m_time = 0.0f;
	}
}

void AnimationControllerStream::Create(const SePtr<SeInstanceAnimationStreamNode >& streamNode,
	const AnimationControllerStreamInfo& info)
{
	m_pStreamNode = streamNode;

	m_nameHash = info.m_nameHash;
	m_animName = info.m_animName;
	m_priority = info.m_priority;
	m_looping = info.m_looping;
	m_queueTime = info.m_queueTime;

	Reset();
}

// the stream's play fraction, 0 without a stream node
float AnimationControllerStream::GetAnimFraction() const
{
	if (m_pStreamNode == 0)
	{
		return 0.0f;
	}
	return m_pStreamNode->GetFraction();
}

// No stream node, the time and weight at zero.
AnimationControllerStream::AnimationControllerStream()
	: m_time(0.0f),
	m_unknown20(0.0f),
	m_unknown24(0),
	m_unknown28(0)
{
}

AnimationControllerStream::~AnimationControllerStream()
{
	m_pStreamNode = 0;
}

#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "cMovingAvg.h"

#include <math.h>

namespace
{
	const unsigned char kTrackState_Tracking = 4;       // below this the finger is not tracked
	const double kSwipeEndSpeedFactor = 0.5;            // 0x00AB4248
}

// Adds a sample to the window (the oldest one drops out when it is full) and updates the average.
void cMovingAvg::AddSample(float sample)
{
	if (m_count == m_capacity)
	{
		m_sum -= m_samples[m_head];
	}

	m_sum += sample;
	m_samples[m_head] = sample;

	++m_head;
	if (m_head >= m_capacity)
	{
		m_head = 0;
	}
	if (m_count < m_capacity)
	{
		++m_count;
	}

	m_average = m_sum / static_cast<float>(m_count);
}

void cGestureBase::AddMovement(float dx, float dy)
{
	m_avgX.AddSample(dx);
	m_avgY.AddSample(dy);
	m_totalDX += dx;
	m_totalDY += dy;
}

// The movement so far and the distance of the swipe.
void cSwipeFilter::GetSwipe(float* dx, float* dy, float* distance) const
{
	*dx = m_totalDX;
	*dy = m_totalDY;
	*distance = m_swipeDistance;
}

cMovingAvg::cMovingAvg(int capacity)
{
	m_sum = 0.0f;
	m_capacity = capacity;
	m_average = 0.0f;
	m_head = 0;
	m_count = 0;
}

void cGestureBase::Update()
{
	if (m_pTouchPad == 0)
	{
		return;
	}

	m_tracker.Update(m_pTouchPad);

	const float x = m_tracker.m_x;
	const float y = m_tracker.m_y;

	if (m_tracker.m_state >= kTrackState_Tracking)
	{
		AddMovement(m_lastX - x, m_lastY - y);
		m_lastX = x;
		m_lastY = y;
	}
	else
	{
		m_lastX = 0.0f;
		m_lastY = 0.0f;
		AddMovement(0.0f, 0.0f);
	}
}

void cSwipeFilter::Update()
{
	cGestureBase::Update();

	m_swipeDetected = 0;

	const float speedX = m_avgX.m_average;
	const float speedY = m_avgY.m_average;
	const float speed = static_cast<float>(sqrt(speedX * speedX + speedY * speedY));
	m_speed = speed;

	const float minDistance = m_minDistance;
	const float startSpeed = m_startSpeed;

	if (m_swiping == 0)
	{
		if (m_avgX.m_count == m_avgX.m_capacity && m_avgY.m_count == m_avgY.m_capacity && startSpeed < speed)
		{
			m_swiping = 1;
			m_startX = m_lastX;
			m_startY = m_lastY;
			m_totalDX = 0.0f;
			m_totalDY = 0.0f;
		}
	}
	else if (speed < static_cast<float>(startSpeed * kSwipeEndSpeedFactor))
	{
		const float dx = m_lastX - m_startX;
		const float dy = m_lastY - m_startY;
		const float distance = static_cast<float>(sqrt(dx * dx + dy * dy));
		m_swiping = 0;
		if (distance >= minDistance)
		{
			m_swipeDistance = distance;
			m_swipeDetected = 1;
		}
	}
}

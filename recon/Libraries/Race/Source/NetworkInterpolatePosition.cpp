// A network racer's position smoother: three interpolators (x, y, z) and the last sample,
// output and error. Reset clears them all.
//
// The classes are in InterpolatePosition.h.
#include "InterpolatePosition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

void InterpolatePosition::Reset()
{
	for (int axis = 0; axis < 3; ++axis)
	{
		SumoNet::NetInterpolate<int, float>& interpolator = m_axes[axis];
		if (interpolator.m_samples != 0)
		{
			for (unsigned int i = 0; i < interpolator.m_count; ++i)
			{
				interpolator.m_samples[i].m_time = 0;
				interpolator.m_samples[i].m_value = 0.0f;
			}
		}
		SumoNet::Polynomial<int, float>& polynomial = interpolator.m_polynomial;
		if (polynomial.m_a != 0 && polynomial.m_b != 0 && polynomial.m_c != 0)
		{
			for (unsigned int i = 0; i < static_cast<unsigned int>(polynomial.m_degree) + 1; ++i)
			{
				polynomial.m_a[i] = 0.0f;
				polynomial.m_b[i] = 0.0f;
				polynomial.m_c[i] = 0.0f;
			}
		}
	}
	m_lastSample = g_SlVector4_Zero;
	m_lastTime = 0;
	m_error = g_SlVector4_Zero;
	m_lastOutput = g_SlVector4_Zero;
}

namespace SumoNet
{
	template class Polynomial<int, float>;
	template class NetInterpolate<int, float>;
}

// The position smoother uses the two newest samples per axis,
// and keeps the error between where it said the racer was and where the next sample put it,
// working it off a tenth at a time.
SlSimdMath::SlVector4* InterpolatePosition::ConvergeError(SlSimdMath::SlVector4* step, int time)
{
	// (the time is not used)
	if (SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_error)).X() < 10.0f)
	{
		const SlSimdMath::SlVec part = SlSimdMath::SlVec(m_error) * 0.1f;
		(SlSimdMath::SlVec(m_error) - part).Store(m_error);
		part.Store(*step);
		return step;
	}
	RaceNetDebugPrintf("Warning: Interpolate position converging error!\n");
	(*step) = m_error;
	m_error = g_SlVector4_Zero;
	return step;
}

InterpolatePosition::InterpolatePosition()
{
	for (int axis = 0; axis < 3; ++axis)
	{
		m_axes[axis].Initialise(5);
	}
	m_lastSample = SlSimdMath::SlVec(g_SlVector4_Zero);
	m_error = SlSimdMath::SlVec(g_SlVector4_Zero);
	m_lastTime = 0;
	m_lastOutput = SlSimdMath::SlVec(g_SlVector4_Zero);
}

InterpolatePosition::~InterpolatePosition()
{
}

SlSimdMath::SlVector4* InterpolatePosition::GetPosition(SlSimdMath::SlVector4* out, int time, bool converge)
{
	const float x = m_axes[0].Linear(time);
	const float y = m_axes[1].Linear(time);
	const float z = m_axes[2].Linear(time);
	SlSimdMath::SlVec position(x, y, z, 0.0f);
	if (converge)
	{
		SlSimdMath::SlVector4 step;
		position = position + SlSimdMath::SlVec(*ConvergeError(&step, time));
	}
	m_lastTime = time;
	position.Store(m_lastOutput);
	*out = m_lastOutput;
	return out;
}

// a new sample: each axis takes it at the front; what the smoother said for its last time is
// compared again and the difference added to the error to work off
void InterpolatePosition::PushBackPosition(unsigned int time, SlSimdMath::SlVector4& position)
{
	m_lastSample = position;
	m_axes[0].PushBack(static_cast<int>(time), m_lastSample.X());
	m_axes[1].PushBack(static_cast<int>(time), m_lastSample.Y());
	m_axes[2].PushBack(static_cast<int>(time), m_lastSample.Z());
	const SlSimdMath::SlVector4 before = SlSimdMath::SlVec(m_lastOutput);
	SlSimdMath::SlVector4 now;
	GetPosition(&now, m_lastTime, false);
	(SlSimdMath::SlVec(now) - SlSimdMath::SlVec(before) + SlSimdMath::SlVec(m_error)).Store(m_error);
}

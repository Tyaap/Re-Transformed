// A curve of float samples (virtual: the destructor, OnInitialise), the samples, the
// default flag (the samples are the shared default and not freed), the capacity, the count, the x
// range (max and min), a y scale and the x step with its inverse. Initialise
// (re)allocates the sample array when it is too small (at least two samples), fills it from the
// argument (padding with its last value) or with zeros, and then calls the virtual OnInitialise
// (empty in the base class). When the allocation fails the curve falls back to the
// built-in two sample default.
// The constants 1.0 are what the arithmetic gives (the double is 0.0).
#include "SlMemory/Common/SlMemory.h"
#include "SlCoreDataCurve.h"

#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

float g_SlCoreDataCurve_DefaultSamples[2];                                   // 0x00E9A8B0

namespace
{
	const unsigned int kAlignment = 0x10;
	const unsigned int kMinimumSamples = 2;
}

SlCoreDataCurve::SlCoreDataCurve()
{
	SetNullData();
}

SlCoreDataCurve::~SlCoreDataCurve()
{
	if (m_usingDefault == 0 && m_pSamples != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pSamples);
	}
}

SlCoreDataCurve& SlCoreDataCurve::operator=(const SlCoreDataCurve& other)
{
	Initialise(other.m_count, other.m_pSamples);
	m_fXMax = other.m_fXMax;
	m_fXMin = other.m_fXMin;
	m_fYScale = other.m_fYScale;
	m_fXStep = other.m_fXStep;
	m_fInvXStep = other.m_fInvXStep;
	return *this;
}

// the built-in two sample curve over 0..1
void SlCoreDataCurve::SetNullData()
{
	m_usingDefault = 1;
	m_count = kMinimumSamples;
	m_capacity = kMinimumSamples;
	m_pSamples = g_SlCoreDataCurve_DefaultSamples;
	SetXLimits(0.0f, 1.0f);
	m_fYScale = 1.0f;
}

void SlCoreDataCurve::SetXLimits(float minimum, float maximum)
{
	m_fXMax = maximum;
	m_fXMin = minimum;
	const float step = (maximum - minimum) / static_cast<float>(m_count - 1);
	m_fXStep = step;
	m_fInvXStep = 1.0f / step;
}

// the smallest and the largest sample, both multiplied by the y scale
void SlCoreDataCurve::GetYLimits(float& minimum, float& maximum) const
{
	const unsigned int count = m_count;
	if (count != 0)
	{
		const float* const first = m_pSamples;
		minimum = first[0];
		maximum = first[0];
	}
	const float* const samples = m_pSamples;
	for (unsigned int i = 1; i < count; ++i)
	{
		const float sample = samples[i];
		if (sample > maximum)
		{
			maximum = sample;
		}
		else if (sample < minimum)
		{
			minimum = sample;
		}
	}
	minimum = minimum * m_fYScale;
	maximum = m_fYScale * maximum;
}

void SlCoreDataCurve::Initialise(unsigned int count, const float* samples)
{
	if (count == 0)
	{
		return;
	}

	if (m_usingDefault != 0 || count > m_capacity)
	{
		if (m_usingDefault != 0)
		{
			m_pSamples = 0;
		}
		if (m_pSamples != 0)
		{
			SlPhysicsAllocator::ms_pFreeFunc(m_pSamples);
		}

		const unsigned int capacity = count >= kMinimumSamples ? count : kMinimumSamples;
		m_capacity = capacity;
		m_pSamples = static_cast<float*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * 4, kAlignment));

		if (m_pSamples != 0)
		{
			m_usingDefault = 0;
		}
		else
		{
			SetNullData();
		}
	}

	if (m_pSamples == 0 || m_usingDefault != 0)
	{
		return;
	}

	m_count = count;

	if (samples == 0)
	{
		for (unsigned int i = 0; i < m_capacity; ++i)
		{
			m_pSamples[i] = 0.0f;
		}
	}
	else
	{
		for (unsigned int i = 0; i < m_capacity; ++i)
		{
			if (i < count)
			{
				m_pSamples[i] = samples[i];
			}
			else
			{
				m_pSamples[i] = samples[count - 1];
			}
		}
	}

	OnInitialise();
}
// the value at x: the sample pair below x (index clamped to the last pair) blended linearly, then
// scaled by the Y scale; x is measured from m_fXMin and never negative
float SlCoreDataCurve::GetValue(float x) const
{
	const float offset = x - m_fXMin > 0.0f ? x - m_fXMin : 0.0f;
	unsigned int index = static_cast<unsigned int>(m_fInvXStep * offset);
	if (index >= m_count - 2)
	{
		index = m_count - 2;
	}
	float within = offset - static_cast<float>(index) * m_fXStep;
	if (0.0f > within)
	{
		within = 0.0f;
	}
	else if (m_fXStep < within)
	{
		within = m_fXStep;
	}
	const float t = m_fInvXStep * within;
	const float* const samples = m_pSamples + index;
	const float value = (1.0f - t) * samples[0] + t * samples[1];
	return value * m_fYScale;
}

// A data curve (its samples at regular x steps from the minimum, the y scale) evaluated with a
// Catmull-Rom spline through the four samples around x (the first and last repeated at the ends);
// x before the minimum gives the first sample. (GetValue above is the linear one.)
// The sample index is a truncating conversion.
float SlCoreDataCurve::GetSplineValue(float x) const
{
	const float offset = x - m_fXMin > 0.0f ? x - m_fXMin : 0.0f;
	unsigned int index = static_cast<unsigned int>(m_fInvXStep * offset);
	if (index >= m_count - 2)
	{
		index = m_count - 2;
	}
	float within = offset - static_cast<float>(index) * m_fXStep;
	if (0.0f > within)
	{
		within = 0.0f;
	}
	else if (m_fXStep < within)
	{
		within = m_fXStep;
	}
	const float* const samples = m_pSamples;
	const float t = m_fInvXStep * within;
	const float p0 = index == 0 ? samples[0] : samples[index - 1];
	const float p1 = m_pSamples[index];
	const float p2 = m_pSamples[index + 1];
	const float p3 = index + 2 < m_count ? samples[index + 2] : samples[index + 1];
	const float t2 = t * t;
	const float cubic = ((p1 * 1.5f - p0 * 0.5f) - p2 * 1.5f) + p3 * 0.5f;
	const float quadratic = (p2 + p2 + (p0 - p1 * 2.5f)) - p3 * 0.5f;
	const float linear = p2 * 0.5f - p0 * 0.5f;
	const float value = p1 + (cubic * t * t2 + quadratic * t2 + linear * t);
	return value * m_fYScale;
}

// Room for `count` samples: a curve that failed, or is too small, takes a new array (the old one
// freed unless it is the default); when the allocation fails the curve falls back to the default.
// The count arrives in EAX and the curve in ESI on the PC.
void SlCoreDataCurve::Reserve(unsigned int count)
{
	if (m_usingDefault == 0 && count <= m_capacity)
	{
		return;
	}
	m_capacity = count;
	void* const samples = SlPhysicsAllocator::ms_pAllocateFunc(count * 4, kAlignment);
	// a pass over the current samples whose body compiles to nothing (the bare loop is kept)
	for (unsigned int i = 0; i < m_count; ++i)
	{
	}
	if (m_usingDefault != 0)
	{
		m_pSamples = 0;
	}
	if (m_pSamples != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pSamples);
	}
	m_pSamples = static_cast<float*>(samples);
	if (samples != 0)
	{
		m_usingDefault = 0;
		return;
	}
	SetNullData();
}

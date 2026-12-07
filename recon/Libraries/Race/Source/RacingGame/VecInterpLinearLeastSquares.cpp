// A tiny ring buffer of up to four (position, value) samples and a straight line fitted through
// them by least squares, separately for each of the four components. Add replaces the value of a
// sample at (nearly) the same position by the average of the two, otherwise appends (the oldest
// goes when the buffer is full) and marks the fit as out of date; FindBestFit computes
// the line when it is asked for (lazily, from Get); Get extrapolates the line to a position, or
// returns the oldest value when there is not enough data.
// The line is evaluated around the middle sample; m_flags bit 0: the fit is up to date.
// Identifiers that are not from the matched symbols are
// descriptive guesses: the member names, kMaxSamples, RaceNetDebugPrintf (a
// printf-like debug output whose name is not known) and all locals. The slot index arithmetic wraps with `& 3`.
#include "SlMemory/Common/SlMemory.h"
#include "VecLinearLeastSquares.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace
{
	using SlSimdMath::SlVector4;

	const unsigned int kMaxSamples = 4;
	const unsigned char kFlag_FitUpToDate = 1;
}

bool VecLinearLeastSquares::IsValid() const
{
	return m_count != 0;
}

void VecLinearLeastSquares::Reset()
{
	m_flags &= static_cast<unsigned char>(~kFlag_FitUpToDate);
	m_head = 0;
	m_count = 0;

	m_offset = g_SlVector4_Zero;
	m_slope = g_SlVector4_Zero;
	for (unsigned int i = 0; i < kMaxSamples; ++i)
	{
		m_positions[i] = g_SlVector4_Zero;
		m_values[i] = g_SlVector4_Zero;
	}
}

void VecLinearLeastSquares::Add(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& value)
{
	using namespace SlSimdMath;
	const unsigned char count = m_count;

	// a sample at the same place only averages its value in (the oldest slot itself is not tested)
	int index = m_head;
	for (int i = 1; i < m_count; ++i)
	{
		++index;
		const int slot = index % static_cast<int>(kMaxSamples);
		const SlVec difference = SlVec(m_positions[slot]) - SlVec(position);
		if ((MoveMask(CmpLe(Abs(difference), _mm_set1_ps(0.001f))) & 0xF) == 0xF)
		{
			SlVector4& target = m_values[slot];
			_mm_store_ps(&target.X(), _mm_add_ps(_mm_load_ps(&target.X()), _mm_load_ps(&value.X())));
			_mm_store_ps(&target.X(), _mm_mul_ps(_mm_load_ps(&target.X()), _mm_set1_ps(0.5f)));
			return;
		}
	}

	const int head = m_head;
	const int slot = (head + count) % static_cast<int>(kMaxSamples);
	if (count == kMaxSamples)
	{
		m_head = static_cast<unsigned char>((head + 1) % static_cast<int>(kMaxSamples));
	}
	else
	{
		m_count = static_cast<unsigned char>(count + 1);
	}

	_mm_store_ps(&m_positions[slot].X(), _mm_load_ps(&position.X()));
	_mm_store_ps(&m_values[slot].X(), _mm_load_ps(&value.X()));
	m_flags &= static_cast<unsigned char>(~kFlag_FitUpToDate);
}

void VecLinearLeastSquares::FindBestFit()
{
	using namespace SlSimdMath;
	const unsigned char count = m_count;
	if (count < 2)
	{
		m_flags |= kFlag_FitUpToDate;
		return;
	}

	if ((m_flags & kFlag_FitUpToDate) == 0)
	{
		const unsigned int samplesCount = count;
		const int head = m_head;
		const int middle = static_cast<int>((samplesCount >> 1) + head) % 4;
		const SlVector4 middleValue = m_values[middle];
		const SlVec middlePosition(m_positions[middle]);

		// sums over the samples of dx, dy, dx*dx and dy*dx, relative to the middle sample
		SlVec dy = SlVec(m_values[head]) - SlVec(middleValue);
		SlVec sumX = SlVec(m_positions[head]) - middlePosition;
		SlVec sumY = dy;
		SlVec sumXX = sumX * sumX;
		SlVec sumXY = dy * sumX;
		int index = head + 1;
		for (int n = 1; n < static_cast<int>(samplesCount); ++n)
		{
			const int slot = index % 4;
			const SlVec dx = SlVec(m_positions[slot]) - middlePosition;
			dy = SlVec(m_values[slot]) - SlVec(middleValue);
			sumX = sumX + dx;
			sumY = sumY + dy;
			sumXX = sumXX + dx * dx;
			sumXY = sumXY + dy * dx;
			++index;
		}

		const SlVec samples = SlVec::Splat(static_cast<float>(static_cast<int>(samplesCount)));
		const SlVector4 denominator = samples * sumXX - sumX * sumX;
		const float length = Sqrt(Sum3(SlSimdMath::SlVec(denominator) * SlSimdMath::SlVec(denominator))).X();
		if (length > 0.0f)
		{
			((sumXX * sumY - sumXY * sumX) / SlSimdMath::SlVec(denominator)).Store(m_offset);
			((samples * sumXY - sumY * sumX) / SlSimdMath::SlVec(denominator)).Store(m_slope);
		}
		else
		{
			RaceNetDebugPrintf("Warning: Denominator would cause divide by zero.\n");
		}
	}
	m_flags |= kFlag_FitUpToDate;
}

SlSimdMath::SlVector4 VecLinearLeastSquares::Get(const SlSimdMath::SlVector4& position) const
{
	if (m_count != 1 && (m_flags & kFlag_FitUpToDate) != 0)
	{
		const int middle = ((m_count >> 1) + m_head) % 4;
		return (SlSimdMath::SlVec(position) - SlSimdMath::SlVec(m_positions[middle])) * SlSimdMath::SlVec(m_slope)
			+ SlSimdMath::SlVec(m_offset) + SlSimdMath::SlVec(m_values[middle]);
	}

	return m_values[m_head];
}

// The newest sample.
void VecLinearLeastSquares::GetTail(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& value) const
{
	const int slot = (m_count + m_head - 1) % 4;
	position = m_positions[slot];
	value = m_values[slot];
}

// the constructor starts empty
VecLinearLeastSquares::VecLinearLeastSquares()
{
	Reset();
}

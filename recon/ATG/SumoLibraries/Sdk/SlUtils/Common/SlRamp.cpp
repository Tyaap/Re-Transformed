#include "SlMemory/Common/SlMemory.h"
#include "SlRamp.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlUtilsAllocator.h"
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlDebug.h"

namespace
{
	const unsigned int kAlignment = 0x10;
	const unsigned int kLookupSize = 0x100;
}

void SlRampf32::Init(unsigned char keyCount, unsigned int withLookup)
{
	m_pPositions = 0;
	m_pValues = 0;
	m_pLookup = 0;
	m_lookupDirty = 0;
	m_count = keyCount;

	if (withLookup == 1)
	{
		m_pLookup = static_cast<unsigned char*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(kLookupSize, kAlignment));
		memset(m_pLookup, 0, kLookupSize);
	}

	const unsigned int bytes = keyCount * 4u;
	m_pPositions = static_cast<float*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(bytes, kAlignment));

	const float step = 1.0f / (m_count - 1);
	for (unsigned int i = 0; i < m_count; ++i)
	{
		m_pPositions[i] = static_cast<float>(i) * step;
	}

	m_pValues = static_cast<float*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(bytes, kAlignment));
	m_lookupDirty = 1;
}

void SlRampf32::ShutDown()
{
	if (m_pLookup != 0)
	{
		SlUtilsAllocator::ms_tCpuAllocator.m_pFree(m_pLookup);
		m_pLookup = 0;
	}
	if (m_pPositions != 0)
	{
		SlUtilsAllocator::ms_tCpuAllocator.m_pFree(m_pPositions);
		m_pPositions = 0;
	}
	if (m_pValues != 0)
	{
		SlUtilsAllocator::ms_tCpuAllocator.m_pFree(m_pValues);
		m_pValues = 0;
	}
	m_pPositions = 0;
	m_pValues = 0;
	m_pLookup = 0;
	m_count = 0;
	m_lookupDirty = 0;
}

void SlRampVector4::ShutDown()
{
	if (m_pLookup != 0)
	{
		SlUtilsAllocator::ms_tCpuAllocator.m_pFree(m_pLookup);
		SetLookup(0);
	}
	m_positions.Free();
	m_values.Free();
	SetLookup(0);
	m_lookupDirty = 0;
	m_count = 0;
}

void SlRampVector4::MoveKeyDown(unsigned int low, unsigned int high)
{
	const __m128 value = SlSimdMath::SlVec(m_values.m_pData[high]).m;
	const SlSimdMath::SlSimdFloat time = m_positions.m_pData[high];
	for (unsigned int i = high; i > low; --i)
	{
		m_values.m_pData[i] = m_values.m_pData[i - 1];
		m_positions.m_pData[i] = m_positions.m_pData[i - 1];
	}
	SlSimdMath::SlVec(value).Store(m_values.m_pData[low]);
	m_positions.m_pData[low] = time;
}

void SlRampVector4::MoveKeyUp(unsigned int low, unsigned int high)
{
	const __m128 value = SlSimdMath::SlVec(m_values.m_pData[low]).m;
	const SlSimdMath::SlSimdFloat time = m_positions.m_pData[low];
	for (unsigned int i = low; i < high; ++i)
	{
		m_values.m_pData[i] = m_values.m_pData[i + 1];
		m_positions.m_pData[i] = m_positions.m_pData[i + 1];
	}
	SlSimdMath::SlVec(value).Store(m_values.m_pData[high]);
	m_positions.m_pData[high] = time;
}

namespace
{
	// moves key `from` to `to`. Kept: ReorderKey keeps the up / down choice at three sites whose own test
	// already decides it (MoveKeyDown x4, MoveKeyUp x3), so the name is a guess
	inline void MoveRampKey(SlRampVector4* ramp, unsigned int from, unsigned int to)
	{
		if (from <= to)
		{
			if (from < to)
			{
				ramp->MoveKeyUp(from, to);
			}
		}
		else
		{
			ramp->MoveKeyDown(to, from);
		}
	}
}

bool SlRampVector4::ReorderKey(bool forward, float time, unsigned int* index)
{
	if (!forward)
	{
		const unsigned int current = *index;
		if (current != 0)
		{
			if (time <= SlSimdMath::SlVec(m_positions.m_pData[0]).X())
			{
				MoveRampKey(this, current, 0);
				*index = 0;
				return true;
			}
			for (int i = 0; i < static_cast<int>(current - 1); ++i)
			{
				if (SlSimdMath::SlVec(m_positions.m_pData[i]).X() <= time && time <= SlSimdMath::SlVec(m_positions.m_pData[i + 1]).X())
				{
					const unsigned int to = i + 1;
					MoveRampKey(this, current, to);
					*index = to;
					return true;
				}
			}
		}
	}
	else
	{
		const unsigned int current = *index;
		const unsigned int last = m_count - 1;
		if (current < last)
		{
			if (SlSimdMath::SlVec(m_positions.m_pData[m_count - 1]).X() <= time)
			{
				MoveRampKey(this, *index, last);
				*index = m_count - 1;
				return true;
			}
			for (int i = static_cast<int>(m_count - 2); static_cast<int>(*index) < i; --i)
			{
				if (SlSimdMath::SlVec(m_positions.m_pData[i]).X() <= time && time <= SlSimdMath::SlVec(m_positions.m_pData[i + 1]).X())
				{
					MoveRampKey(this, *index, i);
					*index = i;
					return true;
				}
			}
		}
	}
	return false;
}

void SlRampVector4::EnsureKeySpacing()
{
	int tries = 0;
	bool moved;
	do
	{
		moved = false;
		for (unsigned char i = 1; i < m_count - 1; ++i)
		{
			if ((SlSimdMath::SlVec(m_positions.m_pData[i]) - SlSimdMath::SlVec(m_positions.m_pData[i - 1])).X() < 1e-06f)
			{
				for (unsigned int key = 0; key < i; ++key)
				{
					const float x = SlSimdMath::SlVec(m_positions.m_pData[key]).X() - 2e-06f;
					const float time = x > 0.0f ? x : 0.0f;
					SlSimdMath::SlVec(_mm_load_ss(&time)).Store(m_positions.m_pData[key]);
				}
				moved = true;
			}
		}
		for (int i = static_cast<int>(m_count - 1); i > 0; --i)
		{
			if ((SlSimdMath::SlVec(m_positions.m_pData[i]) - SlSimdMath::SlVec(m_positions.m_pData[i - 1])).X() < 1e-06f)
			{
				for (int key = static_cast<int>(m_count - 1); key >= i; --key)
				{
					const float x = SlSimdMath::SlVec(m_positions.m_pData[key]).X() + 2e-06f;
					const float time = x < 1.0f ? x : 1.0f;
					SlSimdMath::SlVec(_mm_load_ss(&time)).Store(m_positions.m_pData[key]);
				}
				moved = true;
			}
		}
		++tries;
	} while (moved == true && tries < 100);   // cmp bl, 1 (0x0065057C)
	if (tries >= 100)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlUtils/Common/SlRamp.h", 0x2D8);
		SlDebugPrintf(SlDebugLevel_Error, "SlRampVecor4 cannot ensure valid distances between pairs, multiple elements are too close together");
	}
}

int SlRampVector4::SetKeyTime(unsigned int index, const SlSimdMath::SlSimdFloat& time)
{
	if (index < m_count)
	{
		const float wanted = SlSimdMath::SlVec(time).X();
		SlSimdMath::SlSimdFloat& key = m_positions.m_pData[index];
		const float old = SlSimdMath::SlVec(key).X();
		if (old != wanted)
		{
			const float clamped = wanted < 0.0f ? 0.0f : (wanted > 1.0f ? 1.0f : wanted);
			const bool forward = old < clamped;
			SlSimdMath::SlVec(_mm_load_ss(&clamped)).Store(key);
			unsigned int moved = index;
			ReorderKey(forward, clamped, &moved);
			EnsureKeySpacing();
			m_lookupDirty = 1;
			return static_cast<int>(moved);
		}
		return static_cast<int>(index);
	}
	return -1;
}
void SlRampVector4::Init(unsigned char keyCount, unsigned int withLookup)
{
	SetLookup(0);
	const unsigned int count = keyCount;
	m_lookupDirty = 0;
	m_count = count;
	if (withLookup == 1)
	{
		SetLookup(static_cast<unsigned char*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(kLookupSize, kAlignment)));
		memset(m_pLookup, 0, kLookupSize);
	}
	if (m_positions.m_capacity < count)
	{
		m_positions.Free();
		m_positions.SetData(static_cast<SlSimdMath::SlSimdFloat*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(count * sizeof(SlSimdMath::SlSimdFloat), kAlignment)));
		m_positions.m_capacity = count;
		m_positions.m_size = 0;
	}
	const float last = static_cast<float>(m_count - 1);
	m_positions.m_size = count;
	const SlSimdMath::SlVector4 step = SlSimdMath::SimdFloat(1.0f / last);
	for (unsigned int i = 0; i < m_count; ++i)
	{
		(SlSimdMath::SlVec(SlSimdMath::SimdFloat(static_cast<float>(i))) * SlSimdMath::SlVec(step)).Store(m_positions.m_pData[i]);
	}
	if (m_values.m_capacity < count)
	{
		m_values.Free();
		m_values.SetData(static_cast<SlSimdMath::SlVector4*>(SlUtilsAllocator::ms_tCpuAllocator.m_pAllocLow(count * sizeof(SlSimdMath::SlVector4), kAlignment)));
		m_values.m_capacity = count;
	}
	m_values.m_size = count;
	m_lookupDirty = 1;
}

// the ramp shut down; the members' destructors then free the two arrays
SlRampVector4::~SlRampVector4()
{
	ShutDown();
}

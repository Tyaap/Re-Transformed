#pragma once
// SlRamp.h declares both ramps, SlRampf32 (float keys) and SlRampVector4 (vector keys).
// A ramp of vector keys (SlRamp.cpp): the key times (SlSimdFloats, lane 0 used) and values in two
// 16-byte-aligned arrays, an optional lookup table from position to key, the lookup's dirty flag and the key
// count. The arrays' alignment word and the fill words after it are only written by the constructor.
// Guessed: the names of the array template and of the members.
#include "SlCore/Common/SeWeakPtr.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlUtilsAllocator.h"

namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

class SlRampf32
{
public:
	void GetValue(float position, float* value) const;  // 0x0061DA00
	void Init(unsigned char keyCount, unsigned int withLookup);  // 0x0064FF20
	void ShutDown();  // 0x00650000

	float* m_pPositions; // +0x0
	float* m_pValues; // +0x4
	unsigned char* m_pLookup; // +0x8
	int m_lookupDirty; // +0xC
	unsigned int m_count; // +0x10
};

// a heap array of the ramp code, from the utility library's allocator
template <class T>
class SlRampAlignedArray
{
public:
	SlRampAlignedArray()
		: m_size(0)
		, m_capacity(0)
	{
		m_pad14[0] = 0xADADADAD;
		m_pad14[1] = 0xADADADAD;
		m_pad14[2] = 0xADADADAD;
		m_alignment = 16;
	}

	~SlRampAlignedArray()  // 0x00404330
	{
		Free();
	}

	void SetData(T* data)
	{
		m_pData = data;
	}

	// frees the elements and empties the array
	void Free()
	{
		if (m_pData != 0)
		{
			SlUtilsAllocator::ms_tCpuAllocator.m_pFree(m_pData);
			SetData(0);
		}
		m_size = 0;
		m_capacity = 0;
	}

	SeWeakPtr<T> m_pData; // +0x0 (8 bytes)
	unsigned int m_size; // +0x8
	unsigned int m_capacity; // +0xC
	unsigned int m_alignment; // +0x10  the alignment, 0x10  Guessed: the name.
	unsigned int m_pad14[3]; // +0x14  0xADADADAD
};

class SlRampVector4
{
public:
	SlRampVector4()
		: m_lookupDirty(0)
		, m_count(0)
	{
	}

	~SlRampVector4();  // 0x00401C90
	void GetValue(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4* value) const; // 0x00625960 inline (SlRampVector4.inl)
	void ShutDown();  // 0x00650060
	int SetElementPosition(unsigned int index, const SlSimdMath::SlSimdFloat& time); // 0x006505D0
	void Init(unsigned char keyCount, unsigned int withLookup);  // 0x006506A0
	void MoveKeyDown(unsigned int low, unsigned int high);  // 0x006500D0  key high goes to low
	void MoveKeyUp(unsigned int low, unsigned int high);  // 0x00650180  key low goes to high
	bool ReorderKey(bool forward, float time, unsigned int* index); // 0x00650230
	void EnsureKeySpacing();  // 0x00650410

	void SetLookup(unsigned char* lookup)
	{
		m_pLookup = lookup;
	}

	SlRampAlignedArray<SlSimdMath::SlSimdFloat> m_positions; // +0x0   the key times (lane 0)
	SlRampAlignedArray<SlSimdMath::SlVector4> m_values; // +0x20
	SeWeakPtr<unsigned char> m_pLookup; // +0x40 (8 bytes)  0x100 bytes: the key of each position step
	unsigned int m_lookupDirty; // +0x48  set until the lookup is rebuilt
	unsigned int m_count; // +0x4C
};

#include "SlRampVector4.inl"

#pragma once
#include "SlDecompressTypes.h"
#include "windows.h"
#include "SlDecompressAllocator.h"

class SlDecompBufferSet
{
public:
	static SlDecompBufferSet* Create(bool temporary);  // 0x00564E50 inline (SlDecompress/Common/SlDecompBufferSet.inl)
	void Release()
	{
		if (InterlockedDecrement(&m_refCount) == 0)
		{
			FreeSet();
			g_SlDecompressAllocator.m_pFree(this);
		}
	}  // guessed name: in line at every PC site
	int AllocateBuffer(int group, unsigned int type, unsigned int slot, unsigned int size, bool temporary);  // 0x00417AF0
	void FreeSet();  // 0x00417BE0

	SlMuxFileTypeGroup* m_pTypes; // +0x0
	volatile long m_installing; // +0x4
	SlDecompBufferSetEl* m_pElement; // +0x8
	long volatile m_refCount; // +0xC
	// m_elementsAndFlag: the count above the flag. Guessed: the name.
	enum
	{
		kSetFlag_Temporary = 1
	};

	int m_elementsAndFlag; // +0x10
};

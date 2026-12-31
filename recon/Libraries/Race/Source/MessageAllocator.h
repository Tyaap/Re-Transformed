#pragma once

class MessageAllocator
{
public:
	MessageAllocator();  // 0x00404390
	void Init(unsigned int elementSize, unsigned int count, void* memory);  // 0x007AFA30
	void* Allocate();  // 0x007AFA90
	void Free(void* element);  // 0x007AFAB0
	bool InRange(const void* element) const;  // 0x007AFAD0

	unsigned int m_elementSize; // +0x0
	unsigned int m_count; // +0x4
	unsigned int m_numFree; // +0x8
	void* m_freeList; // +0xC
	char* m_begin; // +0x10
	char* m_end; // +0x14
};

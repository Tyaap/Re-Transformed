#pragma once
#include "SlMemoryManager_SmallBlockPool.h"
#include "SlMemoryManagerBase.h"

class SlMemoryManager_SmallBlock : public SlMemoryManagerBase
{
public:
	void GetBlockDataSizeAndAlignment(const SlMemoryManager_SmallBlockSize* sizes, int count, unsigned int& size, unsigned int& alignment);  // 0x0041EF00
	void Bind(void* memory, unsigned int size, const SlMemoryManager_SmallBlockSize* sizes, int count);  // 0x0041EF60
	void* Alloc(unsigned int size, unsigned int alignment);  // 0x0041F120
	bool Free(void* memory);  // 0x0041F1B0
	bool FullSanityCheck() const;  // 0x0041F240
	static bool CheckIntegrity(const SlMemoryManager_SmallBlock* manager);  // 0x0041F250

	SlMemoryManager_SmallBlockElement* m_pPools; // +0x30
	SlMemoryManager_SmallBlockElement* m_pPoolsEnd; // +0x34
};

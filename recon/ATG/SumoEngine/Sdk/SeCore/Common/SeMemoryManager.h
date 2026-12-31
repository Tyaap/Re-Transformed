#pragma once
#include "SeCore/PcDx9/SeMemoryManager_Platform.h"
#include "SlMemory/Common/SlDebugHeap.h"
#include "SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeMemoryManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x0050C7F0
	SeManagerBase* GetManager() const;  // 0x0050C800
	int GetManagerListVisible();  // 0x0050C820
	unsigned int GetMetaFileSerialise() const;  // 0x0050C830
	void SetMetaFileSerialise(unsigned int serialise);  // 0x0050C840
	virtual ~SeMemoryManager() {}  // scalar deleting destructor
	SE_RTTI* GetSE_RTTIPtr() const;
	static int ms_bCreated;  // 0x00BC3E40
	static SeManagerBase* ms_pSE_RTTI_SINGLETON;  // 0x00E9A368
	static SE_RTTI m_SE_RTTI;  // 0x00EAA298
	static SlDebugHeap<SlMutex>* ms_ptDebugMemory;  // 0x00BC3E38
	static void Report();  // 0x0075B850
	int OnOpen();  // 0x0052CCC0
	void OnClose();  // 0x0075B850
	static void SetCpuMemoryPtr(SlCpuHeap* heap);  // 0x0050C7E0
	SeMemoryManager();  // 0x0050C850
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0050C950
	static bool ValidateHeaps();  // 0x0050C960
	static void CreateMemoryManager();  // 0x0050C9F0
	static void* CpuAllocate(unsigned int size, unsigned int alignment, int, int fromHigh);  // 0x00510820
	static void CpuFree(void* memory, int flags);  // 0x005108A0

	SeMemoryManager_Platform m_tPlatform; // +0xD0
	static SlCpuHeap* ms_ptCpuMemory;  // 0x00BC3E3C
};

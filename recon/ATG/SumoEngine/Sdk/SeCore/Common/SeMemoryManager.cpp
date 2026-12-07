// Stores the CPU heap pointer in a global. The parameter's real type is a pointer to a templated
// heap (SlHeap_ListSmbCombined<...>); the signature is given as void * by an "override:" line
// in w31.manual.csv.
//
// g_SeMemoryManager_cpuHeap is a descriptive guess.
#include "SeMemoryManager.h"
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlHeapListSmbCombined.h"
#include <windows.h>
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeManagerBase.h"
#include "SeCore/PcDx9/SeMemoryManager_Platform.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

class SeMenu;

SlCpuHeap* g_SeMemoryManager_cpuHeap;                                            // 0x00BC3E3C

void SeMemoryManager::SetCpuMemoryPtr(SlCpuHeap* heap)
{
	g_SeMemoryManager_cpuHeap = heap;
}

SlDebugHeap<SlMutex>* SeMemoryManager::ms_ptDebugMemory;                       // 0x00BC3E38

// zero-initialised data of this file (formerly mirrored from the executable)
SeManagerBase* SeMemoryManager::ms_pSE_RTTI_SINGLETON;                // 0x00E9A368

int SeMemoryManager::ms_bCreated;           // 0x00BC3E40
LONG g_SeMemoryManager_ls_bCreated;          // 0x00BC3E4C (CreateMemoryManager's once-only flag)
unsigned int g_SeMemoryManager_ls_bCreated_Guard;  // 0x00BC3E50 (its static local guard)

extern int g_SeMemoryManager_UseSystemAllocator;
SE_RTTI* SeMemoryManager::GetSE_RTTI() const  // 0x0050C7F0
{
	return &SeMemoryManager::m_SE_RTTI;
}

SE_RTTI* SeMemoryManager::GetSE_RTTIPtr() const
{
	return &SeMemoryManager::m_SE_RTTI;
}

SeManagerBase* SeMemoryManager::GetManager() const  // 0x0050C800
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeMemoryManager::GetManagerListVisible()  // 0x0050C820
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeMemoryManager::GetMetaFileSerialise() const  // 0x0050C830
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeMemoryManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0050C840
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the memory report (heap use, printed by the debug builds); empty in the release build, so the
// calls reach the shared empty function (0x0075B850)
void SeMemoryManager::Report()
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59; the class's own override)
int SeMemoryManager::OnOpen()
{
	return 1;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63; the class's own override)
void SeMemoryManager::OnClose()
{
}

// The manager object: registered with SE_RTTI (size 0xD4, the "Core" category), it runs first
// (priority -10000) and keeps its platform part, which knows its owner.
SeMemoryManager::SeMemoryManager()
{
	m_tPlatform.m_pOwner = this;
	m_iPriority = -10000;
}

void SeMemoryManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Core";
}

// the heaps' own checks and Windows' (each heap under its lock), combined with &= (no early outs: every
// check runs).
bool SeMemoryManager::ValidateHeaps()
{
	bool valid = true;
	if (g_SeMemoryManager_cpuHeap != 0)
	{
		SlCpuHeap& heap = *g_SeMemoryManager_cpuHeap;
		heap.m_tMutex.Lock();
		bool heapValid = heap.m_tSmallBlock.FullSanityCheck();
		heapValid &= heap.m_tList.FullSanityCheck();
		heap.m_tMutex.Unlock();
		valid &= heapValid;
	}
	bool gpuValid = true;
	if (SeMemoryManager_Platform::ms_ptGpuMemory != 0)
	{
		SlHeap_SeperateList& heap = *SeMemoryManager_Platform::ms_ptGpuMemory;
		heap.m_tMutex.Lock();
		gpuValid = heap.m_tList.FullSanityCheck();
		heap.m_tMutex.Unlock();
	}
	valid &= gpuValid;
	if (ms_ptDebugMemory != 0)
	{
		valid &= ms_ptDebugMemory->FullSanityCheck();
	}
	valid &= SeMemoryManager_Platform::ValidateSystemHeap();
	return valid;
}

// once only: the memory is made, then the engine's allocation hooks are installed
void SeMemoryManager::CreateMemoryManager()
{
	if ((g_SeMemoryManager_ls_bCreated_Guard & 1) == 0)
	{
		g_SeMemoryManager_ls_bCreated_Guard |= 1;
		InterlockedExchange(&g_SeMemoryManager_ls_bCreated, 0);
	}
	if (InterlockedExchange(&g_SeMemoryManager_ls_bCreated, 1) != 0)
	{
		return;
	}
	SeMemoryManager_Platform::ValidateSystemHeap();
	SeMemoryManager_Platform::CreateDebugMemory();
	SeMemoryManager_Platform::CreateCpuMemory();
	ms_bCreated = 1;
	if (g_SeMemoryManager_UseSystemAllocator == 0)
	{
		Sl_SML::SetSlGlobalMalloc(reinterpret_cast<void*>(&SeMemoryManager::CpuAllocate));
		Sl_SML::SetSlGlobalFree(reinterpret_cast<void*>(&SeMemoryManager::CpuFree));
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Alloc = &SeMemoryManager::CpuAllocate;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free = &SeMemoryManager::CpuFree;
}

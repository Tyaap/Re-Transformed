#pragma once
// Hand-written. CRI's small allocators: the fixed allocator a handle's work area is carved from
// (criFixedAllocator_*, cri_cs.cpp) and the handle manager's pool (crihnmanager_*, criHn_*), and
// the critical section the CRI locks are (criCs_*, CRICRS_*). C linkage.

struct _RTL_CRITICAL_SECTION;
typedef struct _RTL_CRITICAL_SECTION CRITICAL_SECTION;

// a work area handed out front to back, each piece aligned (criFixedAllocator_Allocate)
struct CriFixedAllocator
{
	unsigned char* m_work;              // +0x0 the start
	unsigned char* m_next;              // +0x4 where the next piece goes (before alignment)
	unsigned int m_size;                // +0x8
};

// a pool of equal handles: the handles, a used flag each, how many are in use and the most ever
struct CriHnManager
{
	unsigned int m_handleSize;          // +0x00
	int m_numHandles;                   // +0x04
	int m_numUsed;                      // +0x08
	int m_peakUsed;                     // +0x0C
	unsigned char* m_handles;           // +0x10
	char* m_used;                       // +0x14
	CRITICAL_SECTION* m_cs;             // +0x18
};

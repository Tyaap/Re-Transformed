#pragma once
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriAllocators.h"
#include <stddef.h>

class _criheap_struct;
// Hand-written. The CRI joints made by the criSj* functions (cri_sjrbf.cpp, cri_sjuni.cpp): each
// starts with its interface, its name ("CriSjRbf", "CriSjUni") and its lock (0 when the config
// asked for none). A chunk is two words: its data's address and its size.

struct CriSjObject;

// a piece of a joint's data: where it is and how many bytes (Assumed name; the CRI SDK's chunk)
struct CriSjChunk
{
	unsigned char* m_data;              // +0x0
	unsigned int m_size;                // +0x4
};

// the functions of a stream joint (its m_interface); each kind takes its own object type
struct CriSjInterface
{
	void (*m_destroy)(CriSjObject* sj);                                                          // +0x00
	void (*m_reset)(CriSjObject* sj);                                                            // +0x04
	void (*m_getChunk)(CriSjObject* sj, int lane, unsigned int bytes, CriSjChunk* chunk);         // +0x08
	void (*m_ungetChunk)(CriSjObject* sj, int lane, CriSjChunk* chunk);                          // +0x0C cleared when the lane is bad
	void (*m_putChunk)(CriSjObject* sj, int lane, CriSjChunk* chunk);                            // +0x10 cleared when the lane is bad
	int (*m_getTotalSize)(CriSjObject* sj, int lane);                                            // +0x14
};

struct CriSjObject
{
	CriSjInterface* m_interface;        // writable: the heap variants put their destroy in it
	const char* m_name;
	CRITICAL_SECTION* m_cs;
};

// a ring buffer joint (0x3C bytes): the data on lane 1 and the room on lane 0, the read positions
// of lanes 0 and 1, the buffer, its size and the extra bytes past its end that mirror its start,
// the bytes moved per lane and direction
struct CriSjRbf : CriSjObject
{
	const char* m_userName;  // the config's name (criSj_CreateRingBuffer's caller)
	unsigned int m_lane1Data;
	unsigned int m_lane0Room;
	unsigned int m_readPosition0;
	unsigned int m_readPosition1;
	unsigned char* m_buffer;
	unsigned int m_size;
	unsigned int m_extra;
	unsigned int m_lane0Taken;  // Assumed: bytes taken from lane 0 (GetChunk adds, UngetChunk subtracts)
	unsigned int m_lane0Put;    // Assumed: bytes put on lane 0
	unsigned int m_lane1Taken;  // Assumed: bytes taken from lane 1
	unsigned int m_lane1Put;    // Assumed: bytes put on lane 1
};

// a link of a universal joint's lane (0x10 bytes): the next link and its chunk
struct CriSjChain
{
	CriSjChain* m_next;
	unsigned int m_unknown4;
	CriSjChunk m_chunk;
};

// a universal joint (0x28 bytes): chunks may be split and merged, the four lanes' chains, the
// chain pool and its free list
struct CriSjUni : CriSjObject
{
	int m_splitMerge;  // 1: chunks may be split and merged
	CriSjChain* m_lanes[4];
	CriSjChain* m_chainPool;
	CriSjChain* m_freeChains;
};

// how a ring buffer joint is made (criSjRbf_Create): with a lock, the buffer's size, the extra
// bytes past its end, its alignment and the name the creator gave it
struct CriSjRbfConfig
{
	int m_useCs;                        // +0x00 1: the joint has a lock
	int m_size;                         // +0x04
	int m_extra;                        // +0x08
	int m_align;                        // +0x0C
	const char* m_name;                 // +0x10
};

// how a universal joint is made (criSjUni_Create): with a lock, whether chunks may be split and
// merged, the number of chain links
struct CriSjUniConfig
{
	int m_useCs;                        // +0x00
	int m_splitMerge;                   // +0x04
	int m_numChains;                    // +0x08
};

// the heap variants' part of a config (criSj_CreateRingBuffer / criSj_CreateUniversal set both 1)
struct CriSjHeapConfig
{
	int m_useCs;                        // +0x00
	int m_allocKind;                    // +0x04 the criHeap_Alloc kind
};

// what the heap variants allocate in front of a joint: the heap it is freed to
struct CriSjHeapWork
{
	_criheap_struct* m_heap;            // +0x00
	unsigned int m_unused4;             // +0x04 keeps the joint 8-aligned
};

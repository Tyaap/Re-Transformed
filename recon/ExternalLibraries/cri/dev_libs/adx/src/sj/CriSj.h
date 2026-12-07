#pragma once
#include <stddef.h>
// Hand-written. CRI stream joints (SJ): a joint is an object whose first word points to its
// interface table (the CRI SDK's SJ_IF layout: Destroy is slot 3, GetChunk 6, UngetChunk 7,
// PutChunk 8, GetNumData 9); a chunk is a byte pointer and a length. C linkage, as in the CRI
// middleware.

extern "C"
{
	typedef struct SJCK
	{
		unsigned char* data;
		int len;
	} SJCK;

	typedef struct SJ_OBJ* SJ;
	typedef struct SJ_IF
	{
		void (*QueryInterface)();
		void (*AddRef)();
		void (*Release)();
		void (*Destroy)(SJ sj);
		const void* (*GetUuid)(SJ sj);
		void (*Reset)(SJ sj);
		void (*GetChunk)(SJ sj, int lane, int bytes, SJCK* chunk);
		void (*UngetChunk)(SJ sj, int lane, SJCK* chunk);
		void (*PutChunk)(SJ sj, int lane, SJCK* chunk);
		int (*GetNumData)(SJ sj, int lane);
		int (*IsGetChunk)(SJ sj, int lane, int bytes, int* available);
		void (*EntryErrFunc)(SJ sj, void (*func)(void* object, int code), void* object);
	} SJ_IF;
	struct SJ_OBJ
	{
		const SJ_IF* vtbl;
	};
}

// a joint object copied by value (the multi-threaded MPV decoder keeps 0x48-byte copies of the
// picture's memory joint); Assumed: the state after the interface pointer is opaque
struct MpvSjObject : SJ_OBJ
{
	unsigned int m_state[0x11];
};

// a ring buffer joint (sj_rbf.cpp; 0x48 bytes, 0x300 in a static pool): the data on lane 1 and
// the room on lane 0, the read positions of lanes 0 and 1, the buffer, its size and the extra
// bytes past its end that mirror its start, the bytes moved per lane, the error callback and the
// callback before data is put on lane 1
extern "C"
{
	typedef void (*SjErrorFn)(void* object, int code);
	typedef void (*SjPutCallbackFn)(void* object);
}
struct SjRbf : SJ_OBJ
{
	int m_inUse;
	const void* m_uuid;
	int m_lane1Data;
	int m_lane0Room;
	int m_readPosition0;
	int m_readPosition1;
	unsigned char* m_buffer;
	int m_size;
	int m_extra;
	int m_count28;   // the bytes moved, by lane and direction (+0x28 .. +0x34)
	int m_count2C;
	int m_count30;
	int m_count34;
	SjErrorFn m_errorFn;
	void* m_errorObject;
	SjPutCallbackFn m_putCallback;
	void* m_putObject;
};

// a memory joint (sj_mem.cpp; 0x24 bytes, 0x60 in a static pool): the data left on lane 1, the
// read position, the memory and its size, the error callback; lane 0 holds nothing
struct SjMem : SJ_OBJ
{
	int m_inUse;
	const void* m_uuid;
	int m_lane1Data;
	int m_readPosition;
	unsigned char* m_data;
	int m_size;
	SjErrorFn m_errorFn;
	void* m_errorObject;
};

// a link of a universal joint's chains (0x10 bytes): the next link and its chunk
struct SjChain
{
	SjChain* m_next;
	unsigned int m_unknown4;
	SJCK m_chunk;
};

// a universal joint (sj_uni.cpp; 0x30 bytes, 0xC0 in a static pool): in use, chunks may be split
// and merged, the chains and their count, the free chains, the four lanes, the error callback
struct SjUni : SJ_OBJ
{
	char m_inUse;
	char m_splitMerge;  // 1: chunks may be split and merged
	unsigned char m_unused6[2];
	const void* m_uuid;
	SjChain* m_chains;
	int m_chainCount;
	SjChain* m_freeChains;
	SjChain* m_lanes[4];
	SjErrorFn m_errorFn;
	void* m_errorObject;
};

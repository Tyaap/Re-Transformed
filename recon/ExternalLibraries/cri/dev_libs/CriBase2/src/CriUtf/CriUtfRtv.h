#pragma once
#include <stddef.h>
// Hand-written. CRI UTF tables (cri_usfcmn.cpp, cri_utfrtv.cpp, cri_utfrtv_obj.cpp): a big-endian
// table read through a retriever. C linkage.

// a UTF table's header, read from the big-endian table (0x18 bytes): the rows, strings and data
// (offsets from the table), the table's name (an offset into the strings), the fields, a row's
// size, the records
struct CriUtfHeader
{
	unsigned char m_unknown0;
	unsigned char m_unknown1;
	unsigned short m_rowsOffset;
	unsigned int m_stringsOffset;
	unsigned int m_dataOffset;
	unsigned int m_nameOffset;
	unsigned short m_fieldCount;
	unsigned short m_rowSize;
	unsigned int m_recordCount;
};

// a value (0x10 bytes): its type, then the value (8 to 64-bit numbers, a string, or data with its
// size)
struct CriUtfValue
{
	unsigned char m_type;
	unsigned char m_unused1[7];
	union
	{
		unsigned char m_u8;
		unsigned short m_u16;
		unsigned int m_u32;
		unsigned __int64 m_u64;
		const char* m_string;
		struct
		{
			const unsigned char* m_bytes;
			unsigned int m_byteCount;
		};
		struct
		{
			unsigned int m_low;
			unsigned int m_high;
		};
	};
};

// a field (0x20 bytes): its type, its name, it has a constant value, it is stored per record,
// its offset in a row, the constant value
struct CriUtfField
{
	unsigned int m_type;
	const char* m_name;
	unsigned char m_hasConstant;
	unsigned char m_perRecord;
	unsigned short m_rowOffset;
	unsigned char m_unusedC[4];
	CriUtfValue m_constant;
};

class _criheap_struct;

// the memory a retriever is made in: an allocate and a free function and the CRI heap they use
// (criUtfRtv_CreateWithHeapType passes criUtfRtv_allocByCriHeap / criUtfRtv_freeByCriHeap)
typedef void* (*CriUtfHeapAllocFn)(_criheap_struct* heap, int size, const char* name, int align, int type);
typedef void (*CriUtfHeapFreeFn)(_criheap_struct* heap, void* memory);
struct CriUtfHeap
{
	CriUtfHeapAllocFn m_alloc;          // +0x0
	CriUtfHeapFreeFn m_free;            // +0x4
	_criheap_struct* m_heap;            // +0x8
};

// Assumed: an index over a field (none here: the field -1)
struct CriUtfRtvIndex
{
	int m_field;
	void* m_table;
};

// a retriever (0x60 bytes): its heap (a pointer to the copy that follows), the kind, the
// table and its size, the strings, data and rows, the table's name, the fields and a row's size,
// the records, the fields' descriptions, the index tables, the allocations
struct CriUtfRtv
{
	CriUtfHeap* m_heap;                 // +0x00 points at m_heapCopy
	CriUtfHeap m_heapCopy;              // +0x04
	int m_type;
	const unsigned char* m_table;
	unsigned int m_tableSize;
	const char* m_strings;
	const unsigned char* m_data;
	const unsigned char* m_rows;
	const char* m_name;
	unsigned short m_fieldCount;
	unsigned short m_rowSize;
	unsigned int m_recordCount;
	CriUtfField* m_fields;
	CriUtfRtvIndex m_indexes[4];
	void* m_allocation;
	void* m_tableAllocation;
};

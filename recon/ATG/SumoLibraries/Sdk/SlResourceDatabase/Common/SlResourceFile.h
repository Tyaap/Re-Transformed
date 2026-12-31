#pragma once
// The resource files' format (.cpu.spc, and the materials built into the executable): what SlResourceDatabase_RegisterData reads.
#include <stddef.h>

struct SlResourceHeader;

// one pointer in a chunk's data: in the low two bits how it is fixed up (0 an offset into the
// data, or with a type set into the second buffer; 1 cleared; 2 a resource's name hash; 3 the
// same, and a further offset into the resource), the type above the next two
struct SlResourceReloc
{
	unsigned int m_offset;
	unsigned int m_flags;
};
static_assert(sizeof(SlResourceReloc) == 0x8, "resource file relocation");

// the fix-up kinds (m_flags & 3). Guessed: the names.
enum
{
	kReloc_Offset = 0,
	kReloc_Null = 1,
	kReloc_Resource = 2,
	kReloc_ResourceOffset = 3,
	kReloc_KindMask = 3,
	kReloc_TypeShift = 4
};
const unsigned int kReloc_TypeMask = 0xFFFFFFF0;

// A resource file's first buffer is a run of chunks: a chunk's header and data, then its relocations
// as a chunk of their own, then the next. The file version must be the one this build reads.
struct SlResourceChunk
{
	unsigned int m_type; // +0x00
	unsigned int m_version; // +0x04
	unsigned int m_size; // +0x08 to the next chunk
	unsigned int m_dataSize; // +0x0C
	unsigned int m_secondOffset; // +0x10 how far into the second buffer the chunk goes
	unsigned int m_secondSize; // +0x14
	unsigned int m_unknown18; // +0x18
	unsigned int m_isResource; // +0x1C its data starts with a resource header
	union
	{
		char m_data[1]; // +0x20
		unsigned int m_nameHash; // +0x20 a resource's, the first field of its header
		struct
		{
			unsigned int m_relocationCount; // +0x20
			SlResourceReloc m_relocations[1]; // +0x24
		};
	};

	SlResourceChunk* Next() { return reinterpret_cast<SlResourceChunk*>(reinterpret_cast<char*>(this) + m_size); }
	SlResourceHeader* GetResource() { return reinterpret_cast<SlResourceHeader*>(m_data); }
};
static_assert(offsetof(SlResourceChunk, m_data) == 0x20 && offsetof(SlResourceChunk, m_relocations) == 0x24, "resource file chunk");

#pragma once
// Hand-written (docs/Overrides.csv: hand). A counted constant buffer (0x30 bytes) and its platform
// part:
// - SlConstantBuffer_Create allocates one from the render allocator and constructs
// it (the platform part pointing back at the buffer itself);
// - SlConstantBuffer::Initialise gives it its description (the chunk it is counted
// in and the description, a SlResPtrPair<SlConstantBufferDescChunk,
// SlConstantBufferDesc> in the original's SlConstantBuffer::Create), its size and
// its data (allocated with 16-byte alignment);
// - SlRenderAllocator::Delete<SlConstantBuffer> destructs it (the data freed, then the description's
// chunk released) and gives it back to the allocator; SlResPtr<SlConstantBuffer> drops its
// last reference through it;
// - Lock (SlConstantBuffer_Platform::Lock, SlModelLibrary.cpp) marks it locked and hands out
// the data; the material registration reads the description's
// register table (SlMaterialRegistration::RegisterConstantBuffer);
// - SlRenderer_Platform::SetConstantBuffer uploads it: to its register, or
// with a negative register by its table's ranges.
// Known: the offsets the code touches; the class names (the original's SlConstantBuffer,
// SlConstantBuffer_Platform, SlConstantBufferDesc, SlConstantBufferDescChunk).
// Assumed: the member names; the member set to -1 by Initialise is never read here. Not verified
// against the running game.
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRenderAllocator.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlMaterialMemberRef.h"

class SlRenderContext;
class SlConstantBuffer;

// a run of a buffer's data and the shader constants it goes to
struct SlConstantRegisterRange
{
	unsigned int m_offset;                                  // +0x00 into the data, in bytes
	unsigned int m_register;                                // +0x04
	unsigned int m_count;                                   // +0x08 in vectors
};

struct SlConstantRegisterTable
{
	unsigned int m_count;                                   // +0x00
	SlConstantRegisterRange m_ranges[1];                  // +0x04
};

// the loaded description a buffer is laid out by: its members (with their name hashes) and its
// register table
class SlConstantBufferDesc
{
public:
	// the member with the name hash, 0 when none has it
	const SlShaderConstantDesc* FindMemberByHash(unsigned int hash) const
	{
		for (unsigned int i = 0; i < m_count; ++i)
		{
			if (m_pNameHashes[i] == hash)
			{
				return &m_pMembers[i];
			}
		}
		return 0;
	}

	const SlShaderConstantDesc* m_pMembers;               // +0x00
	char m_unknown4[0x4];
	const SlConstantRegisterTable* m_pRegisters;          // +0x08
	const unsigned int* m_pNameHashes;                      // +0x0C one per member
	unsigned short m_count;                                 // +0x10
};

// the counted chunk a description lives in (only its count is known)
class SlConstantBufferDescChunk
{
public:
	char m_unknown0[0x8];
	volatile long m_refCount;                               // +0x08
};

// the description a buffer is initialised with: its chunk and the description in it (a
// SlResPtrPair; passed by value, both null for the model library's buffers)
struct SlConstantBufferDescRef
{
	SlConstantBufferDescRef() : m_pDesc(0) {}

	SlResPtr<SlConstantBufferDescChunk> m_chunk;
	const SlConstantBufferDesc* m_pDesc;
};

class SlConstantBuffer_Platform
{
public:
	float* Lock(SlRenderContext& context);                // 0x00445490

	SlConstantBuffer* m_pBuffer;                          // +0x00 the buffer itself
};

class SlConstantBuffer : public SlResourceHeader
{
public:
	SlConstantBuffer()
		: m_pData(0)
	{
		m_platform.m_pBuffer = this;
	}

	~SlConstantBuffer()
	{
		if (m_pData != 0)
		{
			g_SlRenderAllocator.Free(m_pData);
		}
	}

	// the data opened for writing (marked locked) and closed again: header functions, no copy; names guessed
	float* Lock(SlRenderContext& context)
	{
		m_locked = 1;
		return m_platform.Lock(context);
	}
	void Unlock()
	{
		m_locked = 0;
	}

	// its register, size and description (the data allocated)
	void Initialise(unsigned int reg, unsigned int size, SlConstantBufferDescRef desc);   // 0x00449280
	// a material instance's buffer from the one it was made from: the description shared, the
	// data its own copy (this in ESI on the PC)
	void CopyFrom(const SlResPtr<SlConstantBuffer>& source);                          // 0x004491A0

	SlConstantBufferDescRef m_desc;                       // +0x0C
	int m_slot;                                             // +0x14 the material's buffer slot (-1 once initialised)
	unsigned int m_size;                                    // +0x18
	int m_locked;                                           // +0x1C
	float* m_pData;                                         // +0x20
	SlConstantBuffer_Platform m_platform;                 // +0x24
	int m_register;                                         // +0x28 (negative: by the table)
	const SlConstantRegisterTable* m_pRegisters;          // +0x2C
};

// a buffer's last reference dropped: the render allocator deletes it.
template <>
struct SlResPtrFree<SlConstantBuffer>
{
	static void Free(SlConstantBuffer* buffer)
	{
		g_SlRenderAllocator.Delete(buffer);
	}
};

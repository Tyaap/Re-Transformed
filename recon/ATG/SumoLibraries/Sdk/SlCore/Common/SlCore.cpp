#include "SlCore.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlDebug.h"
#include "FnvHashLiteral.h"
#include <stdlib.h>
#include <windows.h>

// SlCore's globals: the table (the fallback allocator, then the debug output settings)
// is exported (GrabSlCoreGlobals) so that modules share the main module's; a module asks for it by
// name and keeps its own when the main module has none. The highest-bit search mirrors the
// lowest-bit one with its own nibble table (-1 for 0, then the index of the top bit).
// The fallback allocator puts a 12-byte header in front of each block: the alignment and the
// flags ((alignment & 0xFFFF) * 2 | flag), the distance back to the malloc'd memory, and a
// signature (the FNV-1a hash of "SlFallBackHeader", computed once); a block without it is freed
// as it is.

// the least alignment of a fallback block: the 12-byte header alone would leave 64-bit pointers misaligned
const unsigned int kFallbackMinAlignment = sizeof(void*) == 8 ? 16 : 0;

void _FallbackFree(void* memory, int);
void* _FallbackMallocAlign(unsigned int size, unsigned int alignment, int flags, int);

int g_LowestBitNibbleTable[16] = {
	32, 28, 29, 28, 30, 28, 29, 28,
	31, 28, 29, 28, 30, 28, 29, 28
};  // 0x009EE850

GameAllocatorFunctions g_SlCoreGlobals = { _FallbackMallocAlign, _FallbackFree, _FallbackMallocAlign, _FallbackFree, 0, 0xFBFF, 0, 0, 0, 0, 0, 0, true };  // 0x00B11E38
extern const char* g_pEmptyString = "";  // 0x00B11E6C
extern const wchar_t* g_pEmptyString16 = L"";  // 0x00B11E70 (name guessed; folded with the narrow one)
int g_HighestBitNibbleTable[16] = { -1, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3 }; // 0x009EE810
unsigned int g_uSlFallBackSignature;  // 0x00BC58C4
unsigned int g_uSlFallBackSignatureInit;  // 0x00BC58C8

extern "C" __declspec(dllexport) void SlCore_InitGlobals(GameAllocatorFunctions* globals)
{
	g_pGlobalAllocator = globals;
}

extern "C" __declspec(dllexport) GameAllocatorFunctions* GrabSlCoreGlobals()
{
	return &g_SlCoreGlobals;
}

GameAllocatorFunctions* GetGlobalAllocator()
{
	typedef GameAllocatorFunctions* (*GrabFn)();
	const GrabFn grab = reinterpret_cast<GrabFn>(GetProcAddress(GetModuleHandleA(0), "GrabSlCoreGlobals"));
	GameAllocatorFunctions* globals = 0;
	if (grab != 0)
	{
		globals = grab();
	}
	if (globals == 0)
	{
		globals = &g_SlCoreGlobals;
	}
	g_pGlobalAllocator = globals;
	return globals;
}

int SlHighestBit_Slow(unsigned int value)
{
	int shifted = 0;
	if ((value >> 16) != 0)
	{
		shifted = 16;
		value >>= 16;
	}
	if ((value >> 8) != 0)
	{
		shifted += 8;
		value >>= 8;
	}
	if ((value >> 4) != 0)
	{
		shifted += 4;
		value >>= 4;
	}
	return g_HighestBitNibbleTable[value] + shifted;
}

// Index of the lowest set bit of the argument (32 for zero). The word is shifted left by 16, 8 and 4
// bits where that keeps a set bit, so that its top nibble holds the lowest set nibble; the table then
// gives the bit's position in that nibble, and the total shift is taken off it.
int SlLowestBit_Slow(unsigned int value)
{
	int shifted = 0;

	if ((value << 16) != 0)
	{
		shifted = 16;
		value <<= 16;
	}
	if ((value << 8) != 0)
	{
		shifted += 8;
		value <<= 8;
	}
	if ((value << 4) != 0)
	{
		shifted += 4;
		value <<= 4;
	}
	return g_LowestBitNibbleTable[value >> 28] - shifted;
}

unsigned int SlFallBackHeader::GetExpectedSignature()
{
	if ((g_uSlFallBackSignatureInit & 1) == 0)
	{
		g_uSlFallBackSignatureInit |= 1;
		unsigned int hash = kFnvOffsetBasis;
		for (const char* c = "SlFallBackHeader"; *c != '\0'; ++c)
		{
			hash = hash * kFnvPrime ^ static_cast<int>(*c);
		}
		g_uSlFallBackSignature = hash;
	}
	return g_uSlFallBackSignature;
}

void _FallbackFree(void* memory, int)
{
	if (memory == 0)
	{
		return;
	}
	SlFallBackHeader* const header = static_cast<SlFallBackHeader*>(memory) - 1;
	if (header->m_signature == header->GetExpectedSignature() && header != 0)
	{
		free(reinterpret_cast<char*>(header + 1) - header->m_dataOffset);
		return;
	}
	free(memory);
}

// the header placed at the first aligned position past it in a malloc'd block
SlFallBackHeader* SlFallBackHeader::Create(void* block, unsigned int, unsigned int alignment, unsigned int flags)
{
	if (block == 0)
	{
		return 0;
	}
	const unsigned int align = alignment != 0 ? alignment : 1;
	const size_t data = (reinterpret_cast<size_t>(block) + 0xB + align) & ~static_cast<size_t>(align - 1);
	SlFallBackHeader* const header = reinterpret_cast<SlFallBackHeader*>(data) - 1;     // the aligned address
	header->m_alignAndFlags = (alignment & 0xFFFF) * 2 | (flags & 1);
	header->m_signature = header->GetExpectedSignature();
	header->m_dataOffset = static_cast<unsigned int>(data - reinterpret_cast<size_t>(block));
	return header;
}

void* _FallbackMallocAlign(unsigned int size, unsigned int alignment, int flags, int)
{
	if (SlIsInvalidSize(size))
	{
		return 0;
	}
	if (alignment == 1)
	{
		alignment = 0;
	}
	if (sizeof(void*) == 8 && alignment < kFallbackMinAlignment)
	{
		alignment = kFallbackMinAlignment;
	}
	const unsigned int total = size + sizeof(SlFallBackHeader) + alignment;
	if (total < size || total == 0)
	{
		return 0;
	}
	void* const block = malloc(total);
	if (block == 0)
	{
		return 0;
	}
	SlFallBackHeader* const header = SlFallBackHeader::Create(block, total, alignment, flags);
	return header != 0 ? header + 1 : 0;
}

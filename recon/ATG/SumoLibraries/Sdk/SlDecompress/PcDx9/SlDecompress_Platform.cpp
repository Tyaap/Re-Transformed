#include "SlDecompress/Common/SlDecompressorClasses.h"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include <new>

// The base decompressor's destructor only restores its vtable.
SlDecompressor_Base::~SlDecompressor_Base()
{
}

SlDecompressor_Copy::SlDecompressor_Copy()
{
}

// the decompressor for a fragment kind: 0 copies, 1 inflates
SlDecompressor_Base* SlDecompressor_Base::Allocate(unsigned char kind)
{
	if (kind == 0)
	{
		void* const memory = g_SlDecompressAllocator.m_pAllocHigh(0x38, 4);
		if (memory != 0)
		{
			return new (memory) SlDecompressor_Copy();
		}
	}
	else if (kind == 1)
	{
		void* const memory = g_SlDecompressAllocator.m_pAllocHigh(0x78, 4);
		if (memory != 0)
		{
			return new (memory) SlDecompressor_Deflate();
		}
	}
	return 0;
}

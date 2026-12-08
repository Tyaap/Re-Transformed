#include "SlDecompress/Common/SlDecompressorClasses.h"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include <new>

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
		void* const memory = g_SlDecompressAllocator.m_pAllocHigh(sizeof(SlDecompressor_Copy), 4);
		if (memory != 0)
		{
			return new (memory) SlDecompressor_Copy();
		}
	}
	else if (kind == 1)
	{
		void* const memory = g_SlDecompressAllocator.m_pAllocHigh(sizeof(SlDecompressor_Deflate), 4);
		if (memory != 0)
		{
			return new (memory) SlDecompressor_Deflate();
		}
	}
	return 0;
}

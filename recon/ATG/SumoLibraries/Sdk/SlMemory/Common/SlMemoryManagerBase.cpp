#include "SlMemory.h"
#include "SlMemoryManager_FasterList.h"
#include "SlMemoryManagerBase.h"
#include <string.h>

// floor(log2(value)), with 0 for 0 and for 1
unsigned int SlMemoryManagerBase::FloorLog2(unsigned int value) const
{
	value |= value >> 1;
	value |= value >> 2;
	value |= value >> 4;
	value |= value >> 8;
	value |= value >> 16;
	value >>= 1;
	unsigned int bits = value - ((value >> 1) & 0x55555555);
	bits = ((bits >> 2) & 0x33333333) + (bits & 0x33333333);
	bits = ((bits >> 4) + bits) & 0x0F0F0F0F;
	bits += bits >> 8;
	return ((bits >> 16) + bits) & 0x3F;
}

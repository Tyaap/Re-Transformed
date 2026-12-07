// SlMemoryManagerBase.cpp: split from SlMemoryManager_FasterList.cpp (the Wii U object SlMemoryManagerBase holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "SlMemoryManager_FasterList.h"
#include <string.h>
#include "SlMemoryManagerBase.h"

// the number of bits up to the highest set one (floor(log2(value)) + 1; 0 for 0)
unsigned int SlMemoryManagerBase::FloorLog2(unsigned int value) const
{
	value |= value >> 1;
	value |= value >> 2;
	value |= value >> 4;
	value |= value >> 8;
	value |= value >> 16;
	unsigned int bits = (value >> 1) - ((value >> 2) & 0x55555555);
	bits = ((bits >> 2) & 0x33333333) + (bits & 0x33333333);
	bits = ((bits >> 4) + bits) & 0x0F0F0F0F;
	bits += bits >> 8;
	return ((bits >> 16) + bits) & 0x3F;
}

// Hand-written: the utility library's allocator (SlUtilsAllocator::ms_tCpuAllocator),
// zero until SeUtilsManager::OnOpen copies the engine's heap allocator into it.
#include "SlMemory/Common/SlMemory.h"
#include "SlUtilsAllocator.h"

SlAllocator::HeapAllocator SlUtilsAllocator::ms_tCpuAllocator;           // 0x00BC6AF0

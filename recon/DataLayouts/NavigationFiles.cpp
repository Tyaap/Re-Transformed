// NavigationFiles.cpp: the navigation data (.navpc): one block, used where it was loaded; its pointers are offsets from the block's
// start until Siff::NavData::Navigation::FixupPointers adds the block's address.
// Changing one of these sizes or member offsets breaks reading that data. The classes with pointers are checked in DataConvert's NavigationLayouts.cpp.

#include <stddef.h>

#include "SlMaths/Common/SlVector4.h"

// SlMaths/Common/SlVector4.h
static_assert(sizeof(SlSimdMath::SlVector4) == 0x10, "layout of SlSimdMath::SlVector4");
static_assert(offsetof(SlSimdMath::SlVector4, m) == 0x0, "layout of SlSimdMath::SlVector4");

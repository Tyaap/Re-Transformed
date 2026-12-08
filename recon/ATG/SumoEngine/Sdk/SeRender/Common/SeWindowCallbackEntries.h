#pragma once
// What SeWindowManager keeps per callback type beside the objects: a data array of 8-byte entries, counted with the
// objects, and two untouched words. Guessed: the names.
#include "SeWindowCallbackData.h"
#include "SeCore/Common/Se_TDataArray.h"

struct SeWindowCallbackEntries
{
	Se_TDataArray<SeWindowCallbackData> m_entries; // +0x00 the data passed to each object
	unsigned int m_unknown18[2]; // +0x18
};

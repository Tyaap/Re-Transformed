#pragma once
// Hand-written: what SeWindowManager keeps per callback type beside the objects: a data array of 8-byte entries, counted
// with the objects. The constructor and destructor are the same code as those of another Se_TDataArray, with two untouched
// words. Assumed: the names. Not verified against the running game.
#include "SeWindowCallbackData.h"
#include "SeCore/Common/Se_TDataArray.h"

struct SeWindowCallbackEntries
{
	Se_TDataArray<SeWindowCallbackData> m_entries;     // +0x00 the data passed to each object
	unsigned int m_unknown18[2];                            // +0x18
};

#pragma once
// Hand-written: one of Progress's ten records (Progress, 0x54 bytes each). Known: the size and that
// Progress::Reset clears a leading word and twenty more words per
// record. Assumed: the split into a key word and a value array, and the names.
struct ProgressRecord
{
	unsigned int m_key;             // +0x00
	unsigned int m_values[20];      // +0x04
};

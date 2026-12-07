// Clears the whole progress record (0x3D4 bytes): 35 header words, then ten 0x54 byte records (a key
// word and twenty values).
// Names (m_header, m_records, ProgressRecord) are guesses.
#include "SlMemory/Common/SlMemory.h"
#include "Progress.h"
#include "Libraries/Race/Source/WeaponFx.h"

void Progress::Reset()
{
	for (unsigned int i = 0; i < 35; ++i)
	{
		m_header[i] = 0;
	}
	for (unsigned int r = 0; r < 10; ++r)
	{
		m_records[r].m_key = 0;
		for (unsigned int i = 0; i < 20; ++i)
		{
			m_records[r].m_values[i] = 0;
		}
	}
}
// Copies the stat's one 32-bit value to or from the buffer the editor passes.
// The value is the accumulated time (m_time), copied as its bits.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/StatData/Common/Source/StatTimerParams.h"
#include <string.h>

namespace
{
	const unsigned int kTimerValueSize = 0xC;
}

void StatTimer_Params::GetValue(void* out)
{
	if (out != 0)
	{
		memcpy(out, &m_time, sizeof(m_time));
	}
}

void StatTimer_Params::SetValueFromEditor(void* in)
{
	if (in != 0)
	{
		memcpy(&m_time, in, sizeof(m_time));
	}
}

// 0x004EBF30 (slot 2): the size of the value GetValue / SetValueFromEditor copy
unsigned int StatTimer_Params::GetValueSize()
{
	return 4;
}

void StatTimer_Params::Write(unsigned char*& buffer, unsigned int& size)
{
	WriteHeader(buffer, size);
	*reinterpret_cast<unsigned int*>(buffer) = kTimerValueSize;
	buffer += 4;
	size += 4;
	unsigned int* const value = reinterpret_cast<unsigned int*>(buffer);
	value[0] = m_timerState;
	value[1] = static_cast<unsigned int>(m_mode);
	memcpy(&value[2], &m_time, sizeof(m_time));
	buffer += kTimerValueSize;
	size += kTimerValueSize;
}

int StatTimer_Params::GetStatSize()
{
	return static_cast<int>(m_nameLength) + 0x20;
}

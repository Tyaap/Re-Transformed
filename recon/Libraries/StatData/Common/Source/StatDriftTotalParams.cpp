// Copies the stat's one 32-bit value to or from the buffer the editor passes.
// The value is the total (m_total).
#include "SlMemory/Common/SlMemory.h"
#include "StatDriftTotal_Params.h"

void StatDriftTotal_Params::GetValue(void* out)
{
	if (out != 0)
	{
		*static_cast<unsigned int*>(out) = m_total;
	}
}

void StatDriftTotal_Params::SetValueFromEditor(void* in)
{
	if (in != 0)
	{
		m_total = *static_cast<const unsigned int*>(in);
	}
}

namespace
{
	const unsigned int kDriftTotalValueSize = 0xC;  // the three words +0x54..+0x5C
}

// 0x004EFE90 folded into StatTimer_Params::Write on PC (identical code)
void StatDriftTotal_Params::Write(unsigned char*& buffer, unsigned int& size)
{
	WriteHeader(buffer, size);
	*reinterpret_cast<unsigned int*>(buffer) = kDriftTotalValueSize;
	buffer += 4;
	size += 4;
	unsigned int* const value = reinterpret_cast<unsigned int*>(buffer);
	value[0] = m_driftBest;
	value[1] = m_driftCount;
	value[2] = m_total;
	buffer += kDriftTotalValueSize;
	size += kDriftTotalValueSize;
}

// 0x004EFEE0 folded into StatTimer_Params::GetStatSize on PC (identical code)
int StatDriftTotal_Params::GetStatSize()
{
	return static_cast<int>(m_nameLength) + 0x20;
}

// 0x004EBD40 folded into StatTimer_Params::SetData on PC (identical code)
void StatDriftTotal_Params::SetData(void* data)
{
	const unsigned int* const value = static_cast<const unsigned int*>(data);
	m_driftBest = value[0];
	m_driftCount = value[1];
	m_total = value[2];
}

// own body: the size of the value GetValue / SetValueFromEditor copy (the same code as
// StatTimer_Params::GetValueSize).
unsigned int StatDriftTotal_Params::GetValueSize()
{
	return 4;
}

#include "SlMemory/Common/SlMemory.h"
#include "StatSimple_Params.h"

namespace
{
	// number of bytes of value data that follow the header in the written stream
	const unsigned int kValueSize = 4;

	// GetStatSize: bytes written by WriteHeader before the name (4 x 4) plus the value-size
	// word and the value itself; m_nameLength (the name length, a Stat_BaseParams member) is added
	const int kFixedStatSize = 24;
}

void StatSimple_Params::Write(unsigned char*& buffer, unsigned int& size)
{
	WriteHeader(buffer, size);

	*reinterpret_cast<unsigned int*>(buffer) = kValueSize;
	buffer += 4;
	size += 4;

	*reinterpret_cast<unsigned int*>(buffer) = m_value;
	buffer += 4;
	size += 4;
}

int StatSimple_Params::GetStatSize()
{
	return m_nameLength + kFixedStatSize;
}

void StatSimple_Params::GetValue(void* out)
{
	if (out != 0)
	{
		*static_cast<unsigned int*>(out) = m_value;
	}
}

void StatSimple_Params::SetValueFromEditor(void* in)
{
	if (in != 0)
	{
		m_value = *static_cast<const unsigned int*>(in);
	}
}

void StatSimple_Params::SetData(void* data)
{
	m_value = *static_cast<const unsigned int*>(data);
}

// the size of the value GetValue and SetValueFromEditor copy.
unsigned int StatSimple_Params::GetValueSize()
{
	return kValueSize;
}

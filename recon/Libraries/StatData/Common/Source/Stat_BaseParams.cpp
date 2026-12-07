// Parameter classes that are kept outside their own files.
// A stat's parameters: its type (1 drift total, 2 timer, 3 simple), the hash of its name, the name itself (at most 64
// characters, not terminated) and its length, and flags. The header written before a stat's value holds the type, the
// hash, the flags, the name length and the name. The timer's (and the drift total's) three value words follow a 12-byte
// size word.
// The names WriteHeader, MakeStatName and the members' owners are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "StatSimple_Params.h"
#include "Libraries/StatData/Common/Source/StatTimerParams.h"
#include "Stat_BaseParams.h"
#include <string.h>

namespace
{
	const unsigned int kMaxNameLength = 0x40;
}

// the stat name (m_nameLength characters of m_name) as a string
SlStringT<char> Stat_BaseParams::GetName() const
{
	return SlStringT<char>(m_name, m_nameLength);
}

Stat_BaseParams::Stat_BaseParams(int type, unsigned int hash, SlStringT<char> name, int flags)
{
	m_type = type;
	m_hash = hash;
	m_flags = flags;
	const SlStringT<char> text(name);
	m_nameLength = text.GetLength();
	if (m_nameLength > kMaxNameLength)
	{
		m_nameLength = kMaxNameLength;
	}
	memcpy(m_name, text.AsChar(), m_nameLength);
}

void Stat_BaseParams::WriteHeader(unsigned char*& buffer, unsigned int& size)
{
	*reinterpret_cast<int*>(buffer) = m_type;
	buffer += 4;
	size += 4;
	*reinterpret_cast<unsigned int*>(buffer) = m_hash;
	buffer += 4;
	size += 4;
	*reinterpret_cast<int*>(buffer) = m_flags;
	buffer += 4;
	size += 4;
	const unsigned int length = m_nameLength;
	*reinterpret_cast<unsigned int*>(buffer) = length;
	buffer += 4;
	size += 4;
	const SlStringT<char> name = GetName();
	memcpy(buffer, name.AsChar(), length);
	buffer += length;
	size += length;
}

void StatTimer_Params::SetData(void* data)
{
	const unsigned int* const value = static_cast<const unsigned int*>(data);
	m_timerState = value[0];
	m_mode = static_cast<int>(value[1]);
	memcpy(&m_time, &value[2], sizeof(m_time));
}

StatSimple_Params::StatSimple_Params(SlStringT<char> name, unsigned int value)
	: Stat_BaseParams(kStatType_Simple, name.GetHash(), name, 1)
{
	m_value = value;
}

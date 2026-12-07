#include "SlMemory/Common/SlMemory.h"
#include "NetMessage.h"

namespace SumoNet
{
	NetMessage::NetMessage(unsigned char type)
	{
		m_type = type;
	}
}

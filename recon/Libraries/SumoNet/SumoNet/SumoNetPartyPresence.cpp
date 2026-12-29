#include "SlMemory/Common/SlMemory.h"
#include "NetPartyPresence.h"

// not open yet (the socket's bit 0)
SumoNet::NetPartyPresence::NetPartyPresence()
{
	m_flags &= ~kPresence_SocketOpen;
}

SumoNet::NetPartyPresence::~NetPartyPresence()
{
}

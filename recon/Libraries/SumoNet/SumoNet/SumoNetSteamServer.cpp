// Small helpers, written here as free functions with the object as an argument.
#include "SlMemory/Common/SlMemory.h"
#include "NetCallback.h"
#include "NetEvents.h"
#include "NetInPacket.h"
#include "NetMatch.h"
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetParty.h"
#include "NetPartyPeer.h"
#include "NetPlay.h"
#include "SumoNetVoiceSteam.h"

// a message class's type (shared by many message vtables)
int SumoNet_GetMessageType9()
{
	return 9;
}

// Steam's callback entry (CCallbackBase::Run: the data, the I/O failure flag, the call handle): the
// handler (a member function) called on its object with the data
void SumoNet::NetCallback::Invoke(void* data, bool, unsigned long long)
{
	m_pfnHandler(m_pObject, data);
}

int SumoNet::NetEvents::GetInviteMaster() const
{
	return m_inviteMaster;
}

int SumoNet::NetMatchSearch::GetFoundNum() const
{
	return m_foundCount;
}

const SumoNet::NetMatchFound* SumoNet::NetMatchSearch::GetMatchFound(int index) const
{
	return &m_found[index];
}

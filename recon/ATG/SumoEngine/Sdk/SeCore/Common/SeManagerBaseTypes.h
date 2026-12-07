#pragma once
// Hand-written. The member types of SeManagerBase (laid out from its constructor, destructor and
// the map walks in ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBase.cpp):
//   +0x40 / +0xB0  two pointer arrays (Se_TPointerArray: the managed node types, the RTTI blocks)
//   +0x64 / +0x80  the definition and instance locks (SlMutex)
//   +0x9C / +0xA0  the definition and instance maps (std::map<unsigned int, SeManagedNode*>)
//
// Not verified against the running game. The names are assumed.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include <map>
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

class SeManagedNode;

// what a manager lists as its node types (SeManagerBase::m_nodeTypes): SeMessageManager's message
// handlers (SeMessageManagerTypes.h)
class SeMessageHandlerBase;

// SeApp's lock free list of the managers that asked for one kind of callback (SeApp's list, six of them; SeApp::AddCallback
// grows it, its constructor clears it): the count and capacity are only read and written interlocked
class SeManagerBase;
struct SeManagerCallbackList
{
	SeManagerCallbackList();                // 0x00504F10
	~SeManagerCallbackList();               // 0x00506610 (releases the managers)
	void ReleaseAll();                      // inlined (destructor, SeApp::CloseManagers)

	long m_count;                           // +0x00
	long m_capacity;                        // +0x04
	SeManagerBase** m_ppManagers;         // +0x08
	long m_unknownC;                        // +0x0C
};

// the managers' node maps (the original's std::map<unsigned int, SeManagedNode*>, 0x10 bytes: head, size)
typedef std::map<unsigned int, SeManagedNode*> SeManagedNodeMap;

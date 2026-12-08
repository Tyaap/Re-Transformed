#pragma once
// The member types of SeManagerBase: two pointer arrays (Se_TPointerArray: the managed node types, the RTTI
// blocks), the definition and instance locks (SlMutex) and the definition and instance maps
// (std::map<unsigned int, SeManagedNode*>).
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlMutex.h"
#include "SeTArray.h"
#include <map>
#include <string.h>

class SeManagedNode;

// what a manager lists as its node types (SeManagerBase::m_nodeTypes): SeMessageManager's message
// handlers (SeMessageManagerTypes.h)

class SeManagerBase;
// SeApp's lock free list of the managers that asked for one kind of callback (SeApp's list, six of them; SeApp::AddCallback
// grows it, its constructor clears it): the count and capacity are only read and written interlocked
struct SeManagerCallbackList
{
	SeManagerCallbackList();  // 0x00504F10
	~SeManagerCallbackList();  // 0x00506610 (releases the managers)
	void ReleaseAll();  // releases every manager; the destructor and SeApp::CloseManagers both do this

	long m_count; // +0x00
	long m_capacity; // +0x04
	SeManagerBase** m_ppManagers; // +0x08
	long m_unknownC; // +0x0C
};

// the managers' node maps (std::map<unsigned int, SeManagedNode*>, 0x10 bytes: head, size)
typedef std::map<unsigned int, SeManagedNode*> SeManagedNodeMap;


#include "SeMessageManager.h"
#include "SeNodeBase.inl"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "SeMessageManagerTypes.h"
#include <string.h>
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeApp.h"
#include "SeClockManager.h"
#include "SeManagerBase.h"
#include "SlMemory/Common/SlMemoryManager_FasterList.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

class SeMenu;

// The class's editor category.

SeMessageManager* SeMessageManager::ms_pSE_RTTI_SINGLETON;                      // 0x00E9A360 (read raw)

// A message (0x7C bytes): its time (seconds and fraction), its sender and target nodes, a callback
// object, a value, three words and its name and parameter strings; the attribute "buttons" of
// OnRegisterAttributes build one on the stack and pass it to SeAttribute::AddChild. The manager's helper
// types (the timed queue, the heap and its block tracker, the listener map, the handlers) are in
// SeMessageManagerTypes.h.
// Sending a message hands it to the message manager, when there is one, through a virtual of the manager.

void SeMessageBase::Send()
{
	SeMessageManager* const manager = SeMessageManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		manager->Deliver(this);
	}
}

void SeMessageManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Core";
}

// the entry at the index taken out of the used list, given to the free list and the array closed
// up behind it
void SeTimedQueue::RemoveAt(unsigned int index)
{
	SeTimedQueueEntry* const entry = m_entries[index];
	SeTimedQueueEntry* const next = entry->m_pNext;
	SeTimedQueueEntry* const previous = entry->m_pPrevious;
	if (previous == 0)
	{
		m_pUsed = next;
	}
	else
	{
		previous->m_pNext = next;
	}
	if (next != 0)
	{
		next->m_pPrevious = previous;
	}
	entry->m_pNext = m_pFree;
	m_pFree = entry;
	entry->m_pPrevious = 0;
	const unsigned int last = m_entries.GetSize() - 1;
	for (; index < last; ++index)
	{
		m_entries[index] = m_entries[index + 1];
	}
	m_entries.m_count -= 1;
}

// where an entry with the time goes: after every entry with a later time (the array runs from
// the latest time down)
int SeTimedQueue::FindSlot(float time) const
{
	int low = -1;
	int high = static_cast<int>(m_entries.GetSize());
	while (high - low > 1)
	{
		const int middle = (low + high) >> 1;
		if (time < m_entries[middle]->m_time)
		{
			low = middle;
		}
		else
		{
			high = middle;
		}
	}
	return high;
}

// SlHeap_BasicSingle<SlMemoryManager_FasterList, SlMutex>::SlHeap_BasicSingle(name, flag, flag):
// the heap's name, the memory manager's ("Main"; no blocks, a 32 byte granule), an empty chunk
// list whose sentinel is tagged "TAG{" ... "}GAT", the mutex and no block tracker
SlHeapBasicSingle::SlHeapBasicSingle(const char* name, bool debugFill, bool track)
	: SlMemoryManager_FasterList(name, debugFill), m_pDebugHeap(0), m_bTrack(track)
{
}

// the callback handler's message: the sender is told what the message's kind in the handler's
// table asks (TRIGGER, STOPTRIGGER or RESET)
void SeMessageBaseCallbackHandler::OnMessage(SeMessageBase* message)
{
	SeNodeBase* const owner = message->m_pSender.Get();
	const unsigned int index = static_cast<unsigned int>(message->m_id);
	if (owner == 0 || index >= m_messages.m_count)
	{
		return;
	}
	switch (m_messages.m_pData[index].m_id)
	{
	case SeMessageId_Trigger:
		owner->OnTrigger();
		break;
	case SeMessageId_StopTrigger:
		owner->OnStopTrigger();
		break;
	case SeMessageId_Reset:
		owner->OnReset();
		break;
	}
}

// every entry back on the free list, the array freed (unless not ours), then the free entries
void SeTimedQueue::Clear()
{
	SeTimedQueue* const queue = this;
	for (unsigned int i = 0; i < queue->m_entries.GetSize(); ++i)
	{
		SeTimedQueueEntry* const entry = queue->m_entries[i];
		entry->m_pNext = queue->m_pFree;
		queue->m_pFree = entry;
		entry->m_pPrevious = 0;
	}
	queue->m_pUsed = 0;
	queue->m_entries.m_count = 0;
	if (queue->m_entries.m_ppItems != 0 && (queue->m_entries.m_flags & 0x20000) == 0)
	{
		delete[] queue->m_entries.m_ppItems;
		queue->m_entries.m_ppItems = 0;
	}
	queue->m_entries.m_count = 0;
	queue->m_entries.m_capacity = 0;
	while (queue->m_pFree != 0)
	{
		SeTimedQueueEntry* const entry = queue->m_pFree;
		SeTimedQueueEntry* const next = entry->m_pNext;
		delete entry;
		queue->m_pFree = next;
	}
}

// the queue emptied; the entry array's destructor frees its block
SeTimedQueue::~SeTimedQueue()
{
	Clear();
}

// an entry put into the array at the index (grown by one when full)
void SeTimedQueue::InsertAt(int index, SeTimedQueueEntry* entry)
{
	const unsigned int count = m_entries.GetSize() + 1;
	if (m_entries.m_capacity < count)
	{
		SeTimedQueueEntry** const grown = new (0x20) SeTimedQueueEntry*[count];
		for (unsigned int i = 0; i < m_entries.GetSize(); ++i)
		{
			grown[i] = m_entries[i];
		}
		memset(grown + m_entries.GetSize(), 0, (count - m_entries.m_capacity) * 4);
		if (m_entries.m_ppItems != 0)
		{
			delete[] m_entries.m_ppItems;
			m_entries.m_ppItems = 0;
		}
		m_entries.m_ppItems = grown;
		m_entries.m_capacity = count;
	}
	m_entries[m_entries.GetSize()] = 0;
	m_entries.m_count += 1;
	for (int i = m_entries.GetSize() - 2; i >= index; --i)
	{
		m_entries[i + 1] = m_entries[i];
	}
	m_entries[index] = entry;
}

// the message emptied for reuse: no strings, no sender or target, no data
void SeMessageBase::Reset()
{
	m_name.Clear();
	m_parameter.Clear();
	m_pSender = static_cast<SeNodeBase*>(0);
	m_pTarget = static_cast<SeNodeBase*>(0);
	m_callbackData = 0;
	m_pCallback = 0;
	m_flags = 0;
}

// the in handler's message: the sender set up for the message's kind in the handler's table:
// TRIGGER triggers it, kinds 11..16 switch on flag bits of it (1, 1|4, 1|2, 1|2|4, 4, 2)
void SeMessageBaseInHandler::OnMessage(SeMessageBase* message)
{
	// The empty function called here is left out; its name is unknown.
	SeNodeBase* const owner = message->m_pSender.Get();
	const unsigned int index = static_cast<unsigned int>(message->m_id);
	if (owner == 0 || index >= m_messages.m_count)
	{
		return;
	}
	unsigned int bits;
	switch (m_messages.m_pData[index].m_id)
	{
	case SeMessageId_Trigger:
		owner->OnTrigger();
		return;
	case SeMessageId_Enable:
		bits = 1;
		break;
	case SeMessageId_EnableEnableUpdate:
		bits = 5;
		break;
	case SeMessageId_EnableEnableRender:
		bits = 3;
		break;
	case SeMessageId_EnableEnableUpdateEnableRender:
		bits = 7;
		break;
	case SeMessageId_EnableUpdate:
		bits = 4;
		break;
	case SeMessageId_EnableRender:
		bits = 2;
		break;
	default:
		return;
	}
	owner->ModifyNodeBaseFlags(bits, 0);
}

// A message whose sender is a node and whose
// index names one of this handler's messages: kind 10 stops the sender's trigger (its OnStopTrigger), kinds 11..16 set flag bits of it (1, 1|4, 1|2, 1|2|4, 4, 2) as the node's state setters do.
void SeMessageBaseOutHandler::OnMessage(SeMessageBase* message)
{
	SeNodeBase* const sender = message->m_pSender.Get();
	const unsigned int index = static_cast<unsigned int>(message->m_id);
	if (sender == 0 || index >= m_messages.m_count)
	{
		return;
	}
	unsigned int bits;
	switch (m_messages.m_pData[index].m_id)
	{
	case SeMessageId_StopTrigger:
		sender->OnStopTrigger();
		return;
	case SeMessageId_Enable:
		bits = 1;
		break;
	case SeMessageId_EnableEnableUpdate:
		bits = 5;
		break;
	case SeMessageId_EnableEnableRender:
		bits = 3;
		break;
	case SeMessageId_EnableEnableUpdateEnableRender:
		bits = 7;
		break;
	case SeMessageId_EnableUpdate:
		bits = 4;
		break;
	case SeMessageId_EnableRender:
		bits = 2;
		break;
	default:
		return;
	}
	sender->ModifyNodeBaseFlags(bits, 0);
}

// an entry (from the free list or new) for the value at the time, on the front of the used list
// and in the array at its time's place
void SeTimedQueue::Add(void* value, float time)
{
	SeTimedQueueEntry* entry = m_pFree;
	if (entry != 0)
	{
		m_pFree = entry->m_pNext;
	}
	else
	{
		entry = new SeTimedQueueEntry;
	}
	entry->m_time = time;
	entry->m_pValue = value;
	entry->m_pPrevious = 0;
	entry->m_pNext = m_pUsed;
	if (m_pUsed != 0)
	{
		m_pUsed->m_pPrevious = entry;
	}
	m_pUsed = entry;
	InsertAt(FindSlot(time), entry);
}

// a message handed out: when its target accepts it or it has none, the sender hears it back, then its
// callback, then every listener in the manager's map under the listener lock.
void SeMessageManager::Deliver(SeMessageBase* message)
{
	SeNodeBase* const target = message->m_pTarget.Get();
	if (target != 0 && target->OnSendingMessage(message) == 0)
	{
		return;
	}
	// the sender takes it alone; without one, the callback and then the listeners
	SeNodeBase* const sender = message->m_pSender.Get();
	if (sender != 0)
	{
		sender->OnMessage(message);
		return;
	}
	if (message->m_pCallback != 0)
	{
		static_cast<SeMessageCallback*>(message->m_pCallback)->OnMessage(message);
	}
	if (m_pListeners != 0)
	{
		const SlMutexLock lock(m_listenerMutex);
		for (SeMessageListenerMap::iterator it = m_pListeners->begin(); it != m_pListeners->end(); ++it)
		{
			it->second->OnMessage(message);
		}
	}
}

// a text message (its value, the text as its name) sent from the node the application finds by the key;
// false when there is no such node.
bool SeMessageManager::SendTextToNode(unsigned int key, const SlStringT<char>* text, int value)
{
	SeNodeBase* const node = SeApp::ms_pSingleton->FindManager(key);
	if (node == 0)
	{
		return false;
	}
	SeMessageBase message;
	message.m_value = value;
	if (&message.m_name != text)
	{
		message.m_name = *text;
	}
	message.m_pSender = node;
	Deliver(&message);
	return true;
}

// a message with a callback object and no sender node to the receiver; false (and nothing sent)
// without a callback
bool SeMessageManager::SendFromId(int first, int second, int third, const int* value, void* callback, SeNodeBase* receiver)
{
	if (callback == 0)
	{
		return false;
	}
	SeMessageBase message;
	message.m_value = value != 0 ? *value : 0;
	message.m_group = first;
	message.m_id = third;
	message.m_kind = second;
	message.m_pSender = static_cast<SeNodeBase*>(0);
	message.m_pCallback = callback;
	message.m_pTarget = receiver;
	message.m_timeSeconds = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds;
	message.m_timeFraction = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
	Deliver(&message);
	return true;
}

// a message from a sender node to the receiver; false without a sender
bool SeMessageManager::SendFromNode(int first, int second, int third, const int* value, SeNodeBase* sender, SeNodeBase* receiver)
{
	if (sender == 0)
	{
		return false;
	}
	SeMessageBase message;
	message.m_value = value != 0 ? *value : 0;
	message.m_group = first;
	message.m_id = third;
	message.m_kind = second;
	message.m_pSender = sender;
	message.m_pCallback = 0;
	message.m_pTarget = receiver;
	message.m_timeSeconds = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds;
	message.m_timeFraction = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
	Deliver(&message);
	return true;
}

// a message stamped with the clock's time and queued at that time, under the queue lock
void SeMessageManager::QueueTimed(SeMessageBase* message)
{
	if (message == 0)
	{
		return;
	}
	const SlMutexLock lock(m_queueMutex);
	const SeClockManager* const clocks = SeClockManager::ms_pSE_RTTI_SINGLETON;
	message->m_timeSeconds = clocks->m_clock.m_seconds;
	message->m_timeFraction = clocks->m_clock.m_fraction;
	m_queue.Add(message, static_cast<float>(message->m_timeSeconds) + message->m_timeFraction);
}

// a handler of the manager named "Invalid", with no messages (a grow step of 1)
SeMessageHandlerBase::SeMessageHandlerBase(SeManagerBase* manager)
{
	m_pManager = manager;
	m_name = "Invalid";
}

// each message's string freed, the array freed (unless flag 0x4000 says it is not the
// handler's), then the name
SeMessageHandlerBase::~SeMessageHandlerBase()
{
}

// SlHeap_BasicSingle<SlMemoryManager_FasterList, SlMutex>::Free: the block given back to the memory
// manager under the heap's mutex, then forgotten by the debug heap if there is one
void SlHeapBasicSingle::Free(void* memory)
{
	const SlMutex& lock = m_mutex;
	lock.Lock();
	SlMemoryManager_FasterList::Free(memory);
	lock.Unlock();
	SlDebugHeap<SlMutex>* const debugHeap = m_pDebugHeap;
	if (debugHeap != 0)
	{
		debugHeap->RemoveAllocation(memory);
	}
}

// every queued message dropped unsent, under the queue lock
int SeMessageManager::OnReset()
{
	const SlMutexLock lock(m_queueMutex);
	while (m_queue.m_entries.GetSize() != 0)
	{
		SeMessageBase* const message = static_cast<SeMessageBase*>(m_queue.Last());
		if (message == 0)
		{
			break;
		}
		m_queue.RemoveAt(m_queue.m_entries.GetSize() - 1);
		message->Reset();
		if (m_pHeap != 0)
		{
			m_pHeap->Free(message);
		}
	}
	return 1;
}

// the queued messages whose time has come delivered, earliest first, and recycled
void SeMessageManager::OnUpdate()
{
	if (m_queue.m_entries.GetSize() == 0)
	{
		return;
	}
	const SlMutexLock lock(m_queueMutex);
	// The empty function called here is left out; its name is unknown.
	SeMessageBase* message = static_cast<SeMessageBase*>(m_queue.Last());
	for (;;)
	{
		const float due = static_cast<float>(message->m_timeSeconds) + message->m_timeFraction;
		const float now = static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
		if (now < due)
		{
			break;
		}
		m_queue.RemoveAt(m_queue.m_entries.GetSize() - 1);
		Deliver(message);
		message->Reset();
		if (m_pHeap != 0)
		{
			m_pHeap->Free(message);
		}
		message = static_cast<SeMessageBase*>(m_queue.Last());
		if (message == 0)
		{
			break;
		}
	}
}

// a message posted: sent now, destroyed (not freed) and given back to the heap, unless it is marked to
// wait (bit 0 of its flag word) or the time it carries has not come, when it is queued for that time;
// under the queue lock.
void SeMessageManager::Post(SeMessageBase* message)
{
	if (message == 0)
	{
		return;
	}
	const SlMutexLock lock(m_queueMutex);
	// queued when flagged to wait, or when its time (a negative fraction = now) is still to come
	if ((message->m_flags & 1) != 0
		|| (!(message->m_timeFraction < 0.0f)
			&& !(static_cast<float>(message->m_timeSeconds) + message->m_timeFraction
				<= static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction)))
	{
		m_queue.Add(message, message->m_timeFraction + static_cast<float>(message->m_timeSeconds));
	}
	else
	{
		Deliver(message);
		message->Reset();
		message->~SeMessageBase();
		SlHeapBasicSingle* const heap = m_pHeap;
		if (heap != 0)
		{
			heap->Free(message);
		}
	}
}

// nothing of its own: the members go (the timed queue, the two locks, the three handlers: callback,
// out, in), then the manager
SeMessageManager::~SeMessageManager()
{
}

SE_RTTI* SeMessageManager::GetSE_RTTI() const  // 0x0050E330
{
	return &SeMessageManager::m_SE_RTTI;
}

SE_RTTI* SeMessageManager::GetSE_RTTIPtr() const
{
	return &SeMessageManager::m_SE_RTTI;
}

SeManagerBase* SeMessageManager::GetManager() const  // 0x0050E340
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeMessageManager::GetManagerListVisible()  // 0x0050E360
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeMessageManager::GetMetaFileSerialise() const  // 0x0050E370
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeMessageManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0050E380
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void SeMessageManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// a message appended; a full array grows by the step into a new 16-aligned block, and the step
// becomes half the capacity plus one (0xFFFF at most)
void SeMessageHandlerBase::AddMessage(SlStringT<char> name, unsigned int id)
{
	m_messages.Add(SeMessageDefine(name, id));
}

// the handler for messages into a node: "BASEIN", the enable messages and TRIGGER (9)
SeMessageBaseInHandler::SeMessageBaseInHandler(SeManagerBase* manager)
	: SeMessageHandlerBase(manager)
{
	m_name = "BASEIN";
	AddMessage("INVALID", SeMessageId_Invalid);
	AddMessage("ENABLE", SeMessageId_Enable);
	AddMessage("ENABLE_ENABLEUPDATE", SeMessageId_EnableEnableUpdate);
	AddMessage("ENABLE_ENABLERENDER", SeMessageId_EnableEnableRender);
	AddMessage("ENABLE_ENABLEUPDATE_ENABLERENDER", SeMessageId_EnableEnableUpdateEnableRender);
	AddMessage("ENABLEUPDATE", SeMessageId_EnableUpdate);
	AddMessage("ENABLERENDER", SeMessageId_EnableRender);
	AddMessage("ENABLEUPDATE_ENABLERENDER", SeMessageId_EnableUpdateEnableRender);
	AddMessage("TRIGGER", SeMessageId_Trigger);
}

// the handler for messages out of a node: "BASEOUT", the enable messages and STOP_TRIGGER (10)
SeMessageBaseOutHandler::SeMessageBaseOutHandler(SeManagerBase* manager)
	: SeMessageHandlerBase(manager)
{
	m_name = "BASEOUT";
	AddMessage("INVALID", SeMessageId_Invalid);
	AddMessage("ENABLE", SeMessageId_Enable);
	AddMessage("ENABLE_ENABLEUPDATE", SeMessageId_EnableEnableUpdate);
	AddMessage("ENABLE_ENABLERENDER", SeMessageId_EnableEnableRender);
	AddMessage("ENABLE_ENABLEUPDATE_ENABLERENDER", SeMessageId_EnableEnableUpdateEnableRender);
	AddMessage("ENABLEUPDATE", SeMessageId_EnableUpdate);
	AddMessage("ENABLERENDER", SeMessageId_EnableRender);
	AddMessage("ENABLEUPDATE_ENABLERENDER", SeMessageId_EnableUpdateEnableRender);
	AddMessage("STOP_TRIGGER", SeMessageId_StopTrigger);
}

// the callback handler: "CALLBACK" with TRIGGER (9), STOPTRIGGER (10) and RESET (19)
SeMessageBaseCallbackHandler::SeMessageBaseCallbackHandler(SeManagerBase* manager)
	: SeMessageHandlerBase(manager)
{
	m_name = "CALLBACK";
	AddMessage("INVALID", SeMessageId_Invalid);
	AddMessage("TRIGGER", SeMessageId_Trigger);
	AddMessage("STOPTRIGGER", SeMessageId_StopTrigger);
	AddMessage("RESET", SeMessageId_Reset);
}

// SeMessageManager(): a manager with the in, out and callback handlers, the listener and queue
// locks, an empty timed queue (grow step 1), no heap, no memory and no listeners
SeMessageManager::SeMessageManager()
	: m_inHandler(this), m_outHandler(this), m_callbackHandler(this)
{
	SeMessageManager* const manager = this;
	manager->m_queue.m_pUsed = 0;
	manager->m_queue.m_pFree = 0;
	manager->m_pHeap = 0;
	manager->m_openFlags = 0;
	manager->m_pMemory = 0;
	manager->m_pListeners = 0;
}

// the manager joins the application's update (callback 1), takes its message memory (0x19000
// bytes, 2 MB with the editor tools on), lists its three handlers as its nodes, makes its listener
// map and the "SeMessageManager" heap over the memory; 0 when the memory, the map or the heap
// cannot be had
int SeMessageManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	unsigned int size = 0x19000;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		size = 0x200000;
	}
	m_pMemory = new unsigned char[size];
	if (m_pMemory == 0)
	{
		return 0;
	}
	m_nodeTypes.Add(&m_inHandler);
	m_nodeTypes.Add(&m_outHandler);
	m_nodeTypes.Add(&m_callbackHandler);
	m_pListeners = new SeMessageListenerMap;
	if (m_pListeners == 0)
	{
		return 0;
	}
	m_pHeap = new SlHeapBasicSingle("SeMessageManager", false, true);
	if (m_pHeap == 0)
	{
		return 0;
	}
	m_pHeap->Bind(m_pMemory, size);
	return 1;
}

// closing: the listeners and their map go, then the heap and its memory, the node types (the
// array storage unless it is not the manager's) and the timed queue
void SeMessageManager::OnClose()
{
	m_pListeners->clear();
	delete m_pListeners;
	delete m_pHeap;
	m_pHeap = 0;
	delete[] m_pMemory;
	m_pMemory = 0;
	if (m_nodeTypes.m_ppItems != 0 && (m_nodeTypes.m_flags & 0x20000) == 0)
	{
		delete[] m_nodeTypes.m_ppItems;
		m_nodeTypes.m_ppItems = 0;
	}
	m_nodeTypes.m_count = 0;
	m_nodeTypes.m_capacity = 0;
	m_queue.Clear();
}

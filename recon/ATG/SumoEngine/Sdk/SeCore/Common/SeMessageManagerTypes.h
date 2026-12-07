#pragma once
// The message manager's helper types (ATG/SumoEngine/Sdk/SeCore/Common/SeMessageManager.cpp): its timed
// queue, the heap its messages come from (and the tree that tracks the heap's blocks), the listener map
// and the message handlers. Layouts from SeMessageManager.cpp; not verified against the running game.
#include "SlMemory/Common/SlMemoryManager_FasterList.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlDebugHeap.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/Se_TDataArray.h"
#include <map>

class SeManagerBase;
class SeMessageBase;

// an entry of a timed queue: the value, the links of the used / free list and the value's time
struct SeTimedQueueEntry
{
	SeTimedQueueEntry() : m_pNext(0), m_pPrevious(0) {}
	void* m_pValue;                         // +0x0
	SeTimedQueueEntry* m_pNext;             // +0x4
	SeTimedQueueEntry* m_pPrevious;         // +0x8
	float m_time;                           // +0xC
};

// a queue of values by time: the used entries (a list), the free ones (a list) and the used ones
// sorted by time, the latest first (an array; flags 0x10000 = it owns what it points at, 0x20000 =
// the array is not the queue's)
struct SeTimedQueue
{
	SeTimedQueueEntry* m_pUsed;             // +0x0
	SeTimedQueueEntry* m_pFree;             // +0x4
	Se_TPointerArray<SeTimedQueueEntry> m_entries; // +0x8

	~SeTimedQueue();                        // 0x0050CEF0
	void Clear();                           // 0x0050CE50: every entry freed, the array emptied
	void RemoveAt(unsigned int index);      // 0x0050CB60
	int FindSlot(float time) const;         // 0x0050CBE0
	void InsertAt(int index, SeTimedQueueEntry* entry);// 0x0050CFF0
	void Add(void* value, float time);      // 0x0050D320
	// the latest value, 0 when empty (inline: no PC copy, name guessed)
	void* Last() const { return m_entries.GetSize() != 0 ? m_entries[m_entries.GetSize() - 1]->m_pValue : 0; }
};

// SlHeap_BasicSingle<SlMemoryManager_FasterList, SlMutex>: the memory manager, its mutex, the
// optional block tracker and whether blocks are tracked
struct SlHeapBasicSingle : public SlMemoryManager_FasterList
{
	SlHeapBasicSingle(const char* name, bool debugFill, bool track); // 0x0050CC30
	void Free(void* memory);                // 0x0050DC70

	SlMutex m_mutex;                      // +0x58
	SlDebugHeap<SlMutex>* m_pDebugHeap; // +0x74
	bool m_bTrack;                          // +0x78
	char m_pad79[3];
};

// a message a handler knows: its name and its id
// SeMessageBase::m_kind, the engine's values (the game adds its own from 0x25 up); Guessed: every name, from
// the handlers: SeNodeBase::OnMessage sets / clears the node flags in m_value, a node message carries an
// SeMessageId, a class message an id the receiving class picks (no PC sender).
enum SeMessageKind
{
	SeMessageKind_SetNodeFlags = 2,
	SeMessageKind_ClearNodeFlags = 3,
	SeMessageKind_Node = 4,
	SeMessageKind_Class = 6,
	// the audio event node's kinds (SeAudio_Wwise_Event_InstanceNode::OnMessage)
	SeMessageKind_CollisionTrigger = 0x25,
	SeMessageKind_GameEvent = 0x26,
	SeMessageKind_PlayEvent = 0x2B,  // the parameter control node's (SeAudio_Wwise_ParamControl_InstanceNode::OnMessage)
	SeMessageKind_PlayAudio = 0x2D,
	SeMessageKind_FadeAudio = 0x2E,
};

// Engine node message ids (SeMessageBase::m_id with kind 4, SeMessageHandlerEntry::m_id): names from the engine
// handlers' AddMessage strings and the editor buttons that send them; Guessed: the type name and prefix.
enum SeMessageId
{
	SeMessageId_Invalid = 0,
	SeMessageId_GotoDefinition = 4,
	SeMessageId_CommitBaseFlags = 5,
	SeMessageId_CommitTransform = 6,
	SeMessageId_CommitFullState = 7,
	SeMessageId_Trigger = 9,
	SeMessageId_StopTrigger = 0xA,
	SeMessageId_Enable = 0xB,
	SeMessageId_EnableEnableUpdate = 0xC,
	SeMessageId_EnableEnableRender = 0xD,
	SeMessageId_EnableEnableUpdateEnableRender = 0xE,
	SeMessageId_EnableUpdate = 0xF,
	SeMessageId_EnableRender = 0x10,
	SeMessageId_EnableUpdateEnableRender = 0x11,
	SeMessageId_SynchroniseInstances = 0x12,
	SeMessageId_Reset = 0x13,
	SeMessageId_Connect = 0x14,
	SeMessageId_SyncDataFromDef = 0x16,
};

// a message a handler knows: its name and id (Wii U SeMessageDefine::SeMessageDefine(SlStringT<char>, unsigned int) 0x02049FA8)
struct SeMessageDefine
{
	SeMessageDefine(SlStringT<char> name, unsigned int id) : m_name(name), m_id(id) {}
	SeMessageDefine(const SeMessageDefine& other) : m_name(other.m_name), m_id(other.m_id) {}

	SlStringT<char> m_name;               // +0x0
	unsigned int m_id;                      // +0x20
};

// a message handler (a node type its manager lists): its manager, its name and the messages it knows (an
// array that grows by m_growStep; flag 0x4000 = the array is not the handler's). A message for it is
// handed to OnMessage (the base ignores it).
class SeMessageHandlerBase
{
public:
	SeMessageHandlerBase(SeManagerBase* manager);     // 0x0050DB10
	virtual ~SeMessageHandlerBase();                    // 0x0050DBB0 (deleting form 0x0050ECB0)
	virtual void OnMessage(SeMessageBase*) {}        // 0x0068CB30 (an empty function folded with others)
	void AddMessage(SlStringT<char>, unsigned int);   // 0x0050E390

	SeManagerBase* m_pManager;            // +0x4
	SlStringT<char> m_name;               // +0x8
	Se_TDataArray<SeMessageDefine > m_messages; // +0x28 (Wii U AddMessage 0x0204A06C: Se_TDataArray::Add in line)
	unsigned int m_unknown40[2];            // +0x40
};

class SeMessageBaseInHandler : public SeMessageHandlerBase
{
public:
	SeMessageBaseInHandler(SeManagerBase* manager);   // 0x0050E620
	virtual void OnMessage(SeMessageBase* message);   // 0x0050D190
};

class SeMessageBaseOutHandler : public SeMessageHandlerBase
{
public:
	SeMessageBaseOutHandler(SeManagerBase* manager);  // 0x0050E8B0
	virtual void OnMessage(SeMessageBase* message);   // 0x0050D260
};

// what a message's callback object is told the message through. The objects are made elsewhere;
// only the call is seen here.
class SeMessageCallback
{
public:
	virtual ~SeMessageCallback() {}
	virtual void OnMessage(SeMessageBase* message) = 0;
};

class SeMessageBaseCallbackHandler : public SeMessageHandlerBase
{
public:
	SeMessageBaseCallbackHandler(SeManagerBase* manager); // 0x0050EB40
	virtual void OnMessage(SeMessageBase* message);   // 0x0050CDF0
};

class SeNodeBase;

// the listener map: the listening nodes by key
typedef std::map<unsigned int, SePtr<SeNodeBase> > SeMessageListenerMap;

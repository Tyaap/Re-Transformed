// The game's message queue. Messages come from two fixed pools (0x100 of 0x18 bytes, 0x80 of 0x60 bytes for the types
// with a payload) and wait in a list sorted by the frame they are due (Send's delay counts frames). Each frame Update
// delivers the due ones: to the target receiver, and to every receiver whose mask shares a bit with the message's
// broadcast mask; the message then goes back to its pool. Receivers keep themselves in a global doubly linked list;
// Validate walks it (stamping each receiver) and reports whether it is consistent. Message layout: id, due frame,
// data, target, broadcast mask, next, then the type's payload words.
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "MessageAllocator.h"
#include "MessageManager.h"
#include "MessageReceiver.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlDebug.h"
#include "VehicleAudioTweaks.h"
#include <float.h>
#include <stddef.h>

MessageReceiver* MessageReceiver::s_pMessageReceivers;  // 0x00BCF514
unsigned int MessageManager::s_uiCurrentFrame;  // 0x00BCF518
Message* MessageManager::s_pQueue;  // 0x00BCF51C
void* MessageManager::s_pMessageHeap;  // 0x00BCF520
void* MessageManager::s_pMessageDataHeap;  // 0x00BCF524
int MessageManager::s_iLive;  // 0x00BCF528
int MessageManager::s_iTotalSent;  // 0x00BCF52C
int MessageManager::s_iCurSentThisFrame;  // 0x00BCF530
int MessageManager::s_iMaxSentPerFrame;  // 0x00BCF534
MessageAllocator MessageManager::s_MessagePool;  // 0x00BCF578
MessageAllocator MessageManager::s_MessageDataPool;  // 0x00BCF590
int g_MessageReceiver_ValidateStamp = 1;  // 0x00B67EC4

// a message goes back to the pool it came from
void MessageManager::FreeMsg(Message* message)
{
	if (s_MessagePool.InRange(message))
	{
		s_MessagePool.Free(message);
	}
	else if (s_MessageDataPool.InRange(message))
	{
		s_MessageDataPool.Free(message);
	}
}

// a message given back: one fewer live
void MessageManager::Free(Message* message)
{
	--s_iLive;
	FreeMsg(message);
}

MessageAllocator::MessageAllocator()
	: m_elementSize(0), m_count(0), m_numFree(0), m_freeList(0), m_begin(0), m_end(0)
{
}

unsigned char MessageReceiver::Validate()
{
	++g_MessageReceiver_ValidateStamp;
	unsigned char valid = 1;
	MessageReceiver* previous = 0;
	for (MessageReceiver* receiver = MessageReceiver::s_pMessageReceivers; receiver != 0; receiver = receiver->m_pNext)
	{
		if (receiver->m_validateStamp == g_MessageReceiver_ValidateStamp)
		{
			valid = 0;      // visited twice: the list loops
		}
		if (receiver->m_pPrev != previous)
		{
			valid = 0;
		}
		receiver->m_validateStamp = g_MessageReceiver_ValidateStamp;
		previous = receiver;
	}
	return valid;
}

// a message without its payload is the head alone
static const unsigned int kMessageSize = offsetof(Message, m_payload);
static const unsigned int kNumMessages = 256;
static const unsigned int kNumDataMessages = 128;

void MessageManager::Init()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	MessageManager::s_pMessageHeap = g_pGlobalAllocator->Alloc(kNumMessages * kMessageSize, 16, 1, 0);
	MessageManager::s_MessagePool.Init(kMessageSize, kNumMessages, MessageManager::s_pMessageHeap);
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	MessageManager::s_pMessageDataHeap = g_pGlobalAllocator->Alloc(kNumDataMessages * sizeof(Message), 16, 1, 0);
	MessageManager::s_MessageDataPool.Init(sizeof(Message), kNumDataMessages, MessageManager::s_pMessageDataHeap);
	s_pQueue = 0;
	s_uiCurrentFrame = 0;
	MessageManager::s_iLive = 0;
	MessageManager::s_iTotalSent = 0;
}

// after the last message that is due no later than this one
void MessageManager::Insert(Message* message)
{
	if (s_pQueue == 0)
	{
		s_pQueue = message;
		message->m_pNext = 0;
		return;
	}
	Message* previous = 0;
	Message* current = s_pQueue;
	for (;;)
	{
		if (message->m_dueFrame < current->m_dueFrame)
		{
			if (previous != 0)
			{
				previous->m_pNext = message;
				message->m_pNext = current;
				return;
			}
			message->m_pNext = s_pQueue;
			s_pQueue = message;
			return;
		}
		previous = current;
		if (current->m_pNext == 0)
		{
			break;
		}
		current = current->m_pNext;
	}
	current->m_pNext = message;
	message->m_pNext = 0;
}

const char* MessageManager::GetName(::MsgID id)
{
	switch (id)
	{
	case MSG_RACE_COUNTDOWN_3: return "MSG_RACE_COUNTDOWN_3";
	case MSG_RACE_COUNTDOWN_2: return "MSG_RACE_COUNTDOWN_2";
	case MSG_RACE_COUNTDOWN_1: return "MSG_RACE_COUNTDOWN_1";
	case MSG_RACE_COUNTDOWN_GO: return "MSG_RACE_COUNTDOWN_GO";
	case MSG_RACE_START: return "MSG_RACE_START";
	case MSG_RACE_LAP_COMPLETED: return "MSG_RACE_LAP_COMPLETED";
	case MSG_RACE_COMPLETED: return "MSG_RACE_COMPLETED";
	case MSG_RACE_ELIMINATED: return "MSG_RACE_ELIMINATED";
	case MSG_RACE_TIMEUP: return "MSG_RACE_TIMEUP";
	case MSG_RACE_FAILED: return "MSG_RACE_FAILED";
	case MSG_RACE_DNF: return "MSG_RACE_DNF";
	case MSG_RACE_PODIUM: return "MSG_RACE_PODIUM";
	case MSG_LAP_COMPLETE: return "MSG_LAP_COMPLETE";
	case MSG_DEBUG_FORCE_STOP: return "MSG_DEBUG_FORCE_STOP";
	case MSG_RESPOT: return "MSG_RESPOT";
	case MSG_RESTART: return "MSG_RESTART";
	case MSG_A_RACER_HAS_FINISHED: return "MSG_A_RACER_HAS_FINISHED";
	case MSG_CROSSED_START_FINISH_LINE: return "MSG_CROSSED_START_FINISH_LINE";
	case MSG_RACE_DIRECTOR_PROFILE_SET: return "MSG_RACE_DIRECTOR_PROFILE_SET";
	case MSG_HUMAN_TO_AI: return "MSG_HUMAN_TO_AI";
	case MSG_HUMAN_TO_FADEOUT_AI: return "MSG_HUMAN_TO_FADEOUT_AI";
	case MSG_AI_TO_HUMAN: return "MSG_AI_TO_HUMAN";
	case MSG_LANDPLANE: return "MSG_LANDPLANE";
	case MSG_TRANSFORM_BOAT: return "MSG_TRANSFORM_BOAT";
	case MSG_TRANSFORM_PLANE: return "MSG_TRANSFORM_PLANE";
	case MSG_TRANSFORM_CAR: return "MSG_TRANSFORM_CAR";
	case MSG_RESTART_PRESS_BUTTON: return "MSG_RESTART_PRESS_BUTTON";
	case MSG_RESTART_RELEASE_BUTTON: return "MSG_RESTART_RELEASE_BUTTON";
	case MSG_CONTROLLER_DISCONNECTED: return "MSG_CONTROLLER_DISCONNECTED";
	case MSG_CONTROLLER_RECONNECTED: return "MSG_CONTROLLER_RECONNECTED";
	case MSG_TRIGGER_PHANTOM: return "MSG_TRIGGER_PHANTOM";
	case MSG_WEAPON_PICKUP: return "MSG_WEAPON_PICKUP";
	case MSG_WEAPON_USE_SLOT: return "MSG_WEAPON_USE_SLOT";
	case MSG_WEAPON_HIT: return "MSG_WEAPON_HIT";
	case MSG_ALLSTAR_ACTIVE: return "MSG_ALLSTAR_ACTIVE";
	case MSG_ALLSTAR_HIT_RACER: return "MSG_ALLSTAR_HIT_RACER";
	case MSG_ALLSTAR_TARGET_RACER: return "MSG_ALLSTAR_TARGET_RACER";
	case MSG_ALLSTAR_RACINGLINE: return "MSG_ALLSTAR_RACINGLINE";
	case MSG_WWISE_GAME_AUDIO_EVENT: return "MSG_WWISE_GAME_AUDIO_EVENT";
	case MSG_WWISE_GAME_AUDIO_FADE_EVENT: return "MSG_WWISE_GAME_AUDIO_FADE_EVENT";
	case MSG_WWISE_PAD_RUMBLE: return "MSG_WWISE_PAD_RUMBLE";
	case MSG_SET_AI_CATCHUP: return "MSG_SET_AI_CATCHUP";
	case MSG_SET_AI_WEAPONTRACKING: return "MSG_SET_AI_WEAPONTRACKING";
	case MSG_SET_AI_WEAPONFIRED: return "MSG_SET_AI_WEAPONFIRED";
	case MSG_SET_COOLDOWN_EFFECT: return "MSG_SET_COOLDOWN_EFFECT";
	case MSG_EXIT_GRID_BEHAVIOUR: return "MSG_EXIT_GRID_BEHAVIOUR";
	case MSG_WARPED: return "MSG_WARPED";
	case MSG_CAMEO_PLAY_DROP_ANIM: return "MSG_CAMEO_PLAY_DROP_ANIM";
	case MSG_CAMEO_DROP_ITEM: return "MSG_CAMEO_DROP_ITEM";
	case MSG_HIT_TRANSFORM: return "MSG_HIT_TRANSFORM";
	case MSG_HIT_BOOST: return "MSG_HIT_BOOST";
	case MSG_HIT_WEAPONPOD: return "MSG_HIT_WEAPONPOD";
	case MSG_REMOTE_HIT_CAMEO: return "MSG_REMOTE_HIT_CAMEO";
	default: return "NO MSG NAME AVAILABLE";
	}
}

// a message of a type from its pool, with the type's payload defaults
Message* MessageManager::Create(::MsgID id)
{
	Message* message;
	unsigned int* payload;
	switch (id)
	{
	case MSG_RACE_COUNTDOWN_3: case MSG_RACE_COUNTDOWN_2: case MSG_RACE_COUNTDOWN_1: case MSG_RACE_COUNTDOWN_GO:
	case MSG_RACE_START: case MSG_RACE_LAP_COMPLETED: case MSG_RACE_COMPLETED: case MSG_RACE_ELIMINATED:
	case MSG_RACE_TIMEUP: case MSG_RACE_FAILED: case MSG_RACE_DNF: case MSG_RACE_PODIUM:
	case MSG_LAP_COMPLETE: case MSG_DEBUG_FORCE_STOP: case MSG_RESTART: case MSG_A_RACER_HAS_FINISHED:
	case MSG_CROSSED_START_FINISH_LINE: case MSG_RACE_DIRECTOR_PROFILE_SET: case MSG_HUMAN_TO_AI:
	case MSG_HUMAN_TO_FADEOUT_AI: case MSG_AI_TO_HUMAN: case MSG_LANDPLANE: case MSG_TRANSFORM_BOAT:
	case MSG_TRANSFORM_PLANE:
	case MSG_TRANSFORM_CAR: case MSG_RESTART_PRESS_BUTTON: case MSG_RESTART_RELEASE_BUTTON:
	case MSG_CONTROLLER_DISCONNECTED: case MSG_CONTROLLER_RECONNECTED: case MSG_TRIGGER_PHANTOM:
	case MSG_WEAPON_USE_SLOT: case MSG_WEAPON_HIT:
	case MSG_ALLSTAR_ACTIVE: case MSG_ALLSTAR_HIT_RACER: case MSG_WWISE_GAME_AUDIO_EVENT:
	case MSG_WWISE_GAME_AUDIO_FADE_EVENT: case MSG_EXIT_GRID_BEHAVIOUR: case MSG_WARPED:
	case MSG_CAMEO_PLAY_DROP_ANIM: case MSG_CAMEO_DROP_ITEM:
	case MSG_HIT_TRANSFORM: case MSG_HIT_BOOST: case MSG_HIT_WEAPONPOD:
		message = static_cast<Message*>(MessageManager::s_MessagePool.Allocate());
		break;
	case MSG_RESPOT:      // respot: payload 0, 3, -1
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			payload = message->m_payload;
			payload[1] = 3;
			payload[2] = 0xFFFFFFFF;
			payload[0] = 0;
		}
		break;
	case MSG_WEAPON_PICKUP:      // weapon pickup: -1, 1, 0
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			payload = message->m_payload;
			payload[0] = 0xFFFFFFFF;
			payload[1] = 1;
			payload[2] = 0;
		}
		break;
	case MSG_ALLSTAR_TARGET_RACER: case MSG_ALLSTAR_RACINGLINE: case MSG_WWISE_PAD_RUMBLE:
	case MSG_SET_AI_WEAPONFIRED:
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			// (for the others: their first two words)
			message->m_incomingWeapon.m_pShooter = 0;
			message->m_incomingWeapon.m_pRocket = 0;
		}
		break;
	case MSG_SET_AI_CATCHUP:      // AI catch up: FLT_MAX, 0, 0
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			message->m_catchup.m_speedLimit = FLT_MAX;
			message->m_catchup.m_flags = 0;
			message->m_catchup.m_pAbilities = 0;
		}
		break;
	case MSG_SET_AI_WEAPONTRACKING:
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			message->m_weaponLock.m_pTarget = 0;
			message->m_weaponLock.m_aimStraight = 1;
			message->m_weaponLock.m_aimOffset = 0.0f;
		}
		break;
	case MSG_SET_COOLDOWN_EFFECT:
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			message->m_racerHit.m_severity = 2;
			message->m_racerHit.m_pVictim = 0;
			message->m_racerHit.m_pAttacker = 0;
		}
		break;
	case MSG_REMOTE_HIT_CAMEO:
		message = static_cast<Message*>(MessageManager::s_MessageDataPool.Allocate());
		if (message != 0)
		{
			message->m_pPayloadRacer = 0;
		}
		break;
	default:
		SlDebugPrintfNoLevel("MessageManager::Create() - Unknown msg ID %d - %s\n", static_cast<int>(id), GetName(id));
		return 0;
	}
	if (message != 0)
	{
		message->m_id = id;
		return message;
	}
	SlDebugPrintfNoLevel("MessageManager::Create() - Failed to create msg %s\n", GetName(id));
	return 0;
}

MessageReceiver::MessageReceiver()
{
	Validate();
	m_mask = kGroup_All;
	m_pPrev = 0;
	m_pNext = MessageReceiver::s_pMessageReceivers;
	if (MessageReceiver::s_pMessageReceivers != 0)
	{
		MessageReceiver::s_pMessageReceivers->m_pPrev = this;
	}
	MessageReceiver::s_pMessageReceivers = this;
	m_validateStamp = 0;
	Validate();
}

MessageReceiver::~MessageReceiver()
{
	Validate();
	if (m_pPrev != 0)
	{
		m_pPrev->m_pNext = m_pNext;
	}
	if (m_pNext != 0)
	{
		m_pNext->m_pPrev = m_pPrev;
	}
	if (this == MessageReceiver::s_pMessageReceivers)
	{
		MessageReceiver::s_pMessageReceivers = m_pNext;
	}
	MessageManager::DeleteMessagesFor(this);
	Validate();
}

// queues a message, due "delay" frames from now
Message* MessageManager::Send(::MsgID id, void* data, MessageReceiver* target, unsigned int broadcast, unsigned int delay)
{
	Message* const message = Create(id);
	if (message == 0)
	{
		return 0;
	}
	message->m_pTarget = target;
	message->m_id = id;
	message->m_pData = data;
	message->m_broadcastMask = broadcast;
	message->m_dueFrame = s_uiCurrentFrame + delay;
	Insert(message);
	++MessageManager::s_iLive;
	++MessageManager::s_iTotalSent;
	++s_iCurSentThisFrame;
	return message;
}

void MessageManager::Update()
{
	MessageReceiver::Validate();
	++s_uiCurrentFrame;
	while (s_pQueue != 0 && s_pQueue->m_dueFrame < s_uiCurrentFrame)
	{
		MessageReceiver* const target = s_pQueue->m_pTarget;
		if (target != 0)
		{
			target->OnMsg(s_pQueue);
		}
		const unsigned int broadcast = s_pQueue->m_broadcastMask;
		Message* message = s_pQueue;
		if (broadcast != 0)
		{
			for (MessageReceiver* receiver = MessageReceiver::s_pMessageReceivers; receiver != 0; receiver = receiver->m_pNext)
			{
				if ((receiver->m_mask & broadcast) != 0)
				{
					receiver->OnMsg(message);
					message = s_pQueue;
				}
			}
		}
		s_pQueue = message->m_pNext;
		Free(message);
	}
	if (MessageManager::s_iMaxSentPerFrame < s_iCurSentThisFrame)
	{
		MessageManager::s_iMaxSentPerFrame = s_iCurSentThisFrame;
	}
	s_iCurSentThisFrame = 0;
	MessageReceiver::Validate();
}

// drops every queued message for a receiver
void MessageManager::DeleteMessagesFor(MessageReceiver* receiver)
{
	Message* previous = 0;
	Message* message = s_pQueue;
	while (message != 0)
	{
		Message* const next = message->m_pNext;
		if (message->m_pTarget == receiver)
		{
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				s_pQueue = next;
			}
			Free(message);
		}
		else
		{
			previous = message;
		}
		message = next;
	}
}

void MessageReceiver::OnMsg(Message*)
{
}

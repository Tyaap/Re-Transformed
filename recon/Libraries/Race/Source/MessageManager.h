#pragma once
#include "MsgID.h"

class Message;
class MessageAllocator;
class MessageReceiver;

class MessageManager
{
public:
	static Message* Send(::MsgID id, void* data, MessageReceiver* target, unsigned int broadcast, unsigned int delay);  // 0x006B0000
	static unsigned int s_uiCurrentFrame;  // 0x00BCF518
	static Message* s_pQueue;  // 0x00BCF51C
	static int s_iCurSentThisFrame;  // 0x00BCF530
	static void* s_pMessageHeap;  // 0x00BCF520
	static void* s_pMessageDataHeap;  // 0x00BCF524
	static int s_iLive;  // 0x00BCF528
	static int s_iTotalSent;  // 0x00BCF52C
	static int s_iMaxSentPerFrame;  // 0x00BCF534
	static MessageAllocator s_MessagePool;  // 0x00BCF578
	static MessageAllocator s_MessageDataPool;  // 0x00BCF590
	static void FreeMsg(Message* message);
	static void Free(Message* message);
	static void Init();  // 0x006AFA80
	static void Insert(Message* message);  // 0x006AFB20
	static const char* GetName(::MsgID id);  // 0x006AFB90
	static Message* Create(::MsgID id);  // 0x006AFDC0
	static void Update();  // 0x006B0070
	static void DeleteMessagesFor(MessageReceiver* receiver);  // 0x006B0150
};

#pragma once
#include "MsgID.h"

class Message;
class MessageAllocator;
class MessageReceiver;

class MessageManager
{
public:
    static Message *Send(::MsgID, void*, MessageReceiver*, unsigned int, unsigned int);
    static unsigned int s_uiCurrentFrame;  // 0x00BCF518
    static Message *s_pQueue;  // 0x00BCF51C
    static int s_iCurSentThisFrame;  // 0x00BCF530
    static void *s_pMessageHeap;  // 0x00BCF520
    static void *s_pMessageDataHeap;  // 0x00BCF524
    static int s_iLive;  // 0x00BCF528
    static int s_iTotalSent;  // 0x00BCF52C
    static int s_iMaxSentPerFrame;  // 0x00BCF534
    static MessageAllocator s_MessagePool;  // 0x00BCF578
    static MessageAllocator s_MessageDataPool;  // 0x00BCF590
    static void FreeMsg(Message *message);
    static void Free(Message *message);
    static void Init();  // 0x006AFA80
    static void Insert(Message*);  // 0x006AFB20
    static const char* GetName(::MsgID);  // 0x006AFB90
    static Message* Create(::MsgID);  // 0x006AFDC0 [log-string]
    // Send(MsgID, void*, MessageReceiver*, unsigned int, unsigned int) static;  // 0x006B0000 [callgraph3]
    static void Update();  // 0x006B0070
    static void DeleteMessagesFor(MessageReceiver*);  // 0x006B0150
};

#pragma once

class Message;

class MessageReceiver
{
public:
    virtual ~MessageReceiver(); // 0x006B0220
    virtual void OnMsg(Message*); // 0x0068CB30

    static MessageReceiver *s_pMessageReceivers;  // 0x00BCF514

    static unsigned char Validate();  // 0x006AFA30
    MessageReceiver();  // 0x006AFFC0 [callgraph3]
    // ~MessageReceiver();  // 0x006B01D0

    MessageReceiver * m_pPrev; // +0x4
    MessageReceiver * m_pNext; // +0x8
    unsigned int m_mask; // +0xC
    int m_validateStamp; // +0x10
};

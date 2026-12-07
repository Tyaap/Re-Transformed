#pragma once

class Message;
class MessageReceiver;
class Racer;

class AIArmMessage
{
public:
    AIArmMessage() : m_pFollowRacer(0), m_param1(1), m_param2(0.0f) {}

    unsigned int m_id; // +0x0
    unsigned int m_dueFrame; // +0x4
    void * m_pData; // +0x8
    MessageReceiver * m_pTarget; // +0xC
    unsigned int m_broadcastMask; // +0x10
    Message * m_pNext; // +0x14
    Racer * m_pFollowRacer; // +0x18
    int m_param1; // +0x1C
    float m_param2; // +0x20
};

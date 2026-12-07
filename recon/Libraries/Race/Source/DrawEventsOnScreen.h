#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "DrawEventsOnScreenEvent.h"

class DrawEventsOnScreen
{
public:
    void Update();  // 0x0080E500
    DrawEventsOnScreen(float, float, float);  // 0x0080E610
    ~DrawEventsOnScreen();  // 0x0080E6B0
    void Add(const SlStringT<char>&);  // 0x0080E760

    Se_TDataArray<DrawEventsOnScreenEvent > m_events; // +0x0
    char m_unknown18[0x8];
    float m_position[3]; // +0x20
    int m_slots; // +0x2C
    unsigned int m_life; // +0x30
};

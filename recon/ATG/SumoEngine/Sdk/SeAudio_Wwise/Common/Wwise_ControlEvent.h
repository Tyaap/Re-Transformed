#pragma once
#include "SlCore/Common/SlStringT.h"

class Wwise_ControlEvent
{
public:
    int m_index; // +0x0
    SlStringT<char> m_name; // +0x4
    unsigned int m_wwiseID; // +0x24
};

#pragma once
// Hand-written. The file name is Guessed: SeMessageBase on its own, so that SeAttribute.h (an attribute
// keeps its message by value) does not pull in SeMessageManager.h and with it SeNodeBase.h (the
// include cycle that kept SE_RTTI incomplete in SeNodeBase.inl).
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"

class SeNodeBase;

class SeMessageBase
{
public:
    virtual ~SeMessageBase() { m_name.Clear(); m_parameter.Clear(); } // 0x00451EE0
    virtual void Send(); // 0x0050CB30

    SeMessageBase &operator=(const SeMessageBase&);
    SeMessageBase() { m_timeFraction = 0.0f; m_timeSeconds = 0; m_value = 0; m_kind = 0; m_id = 0; m_group = 0; m_pCallback = 0; m_callbackData = 0; m_allocSize = 0; m_flags = 0; }  // defined inline in the header

    // ~SeMessageBase();  // 0x00451E40
    // SeMessageBase();  // 0x00451F20
    void Reset();  // 0x0050D0F0
    // operator=(const SeMessageBase&);  // 0x0050FDA0

    unsigned int m_timeSeconds; // +0x4
    float m_timeFraction; // +0x8
    SePtr<SeNodeBase > m_pSender; // +0xC
    SePtr<SeNodeBase > m_pTarget; // +0x14
    void * m_pCallback; // +0x1C
    int m_callbackData; // +0x20
    int m_allocSize; // +0x24
    int m_flags; // +0x28
    int m_value; // +0x2C
    int m_kind; // +0x30
    int m_id; // +0x34
    int m_group; // +0x38
    SlStringT<char> m_name; // +0x3C
    SlStringT<char> m_parameter; // +0x5C
};

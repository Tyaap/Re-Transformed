#pragma once
#include "Libraries/Race/Source/RacingGame/RacerAnimInputs.h"
#include "Libraries/Race/Source/RacingGame/uAnimFlags.h"

class Racer;

class RacerAnimParams
{
public:
    void Reset();  // 0x007B03A0
    RacerAnimParams();  // 0x007B0660

    unsigned int m_previousRequest; // +0x0
    unsigned int m_previousFlags; // +0x4
    RacerAnimInputs m_previous; // +0x8
    char m_unknown44[0x4];
    uAnimFlags m_request; // +0x48
    unsigned int m_flags; // +0x4C
    RacerAnimInputs m_current; // +0x50
    unsigned int m_random; // +0x8C
    Racer * m_pRacer; // +0x90
    char m_unknown94[0x4]; // up to the class size 0x98
};

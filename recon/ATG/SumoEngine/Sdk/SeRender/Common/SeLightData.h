#pragma once
#include "SlCore/Common/SlColourf.h"

class SeLightData;

// No vtable of its own; the number of its virtual functions is unknown.
class __declspec(align(16)) SeLightData
{
public:
    void SetLightGroupFlags(unsigned int);  // 0x00548A50
    SeLightData();  // 0x00548AD0

    unsigned int m_lightFlags; // +0x0
    float m_intensity; // +0x4
    float m_range; // +0x8
    float m_falloff; // +0xC
    SlColourf<0, 1, 2, 3> m_colour; // +0x10
    float m_innerAngle; // +0x20
    float m_outerAngle; // +0x24
    unsigned int m_libraryType; // +0x28
    float m_attenuation; // +0x2C
};

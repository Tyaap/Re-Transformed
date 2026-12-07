#pragma once
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"

class SlCameraComponentRubberNeckDef;
class SlCameraSubject;

class SlCameraComponentRubberNeckInstance
{
public:
    int Update(float, const SlCameraSubject*, unsigned int, SlCameraInfo&, float, const SlCameraComponentRubberNeckDef&);
    // Update(float, const SlCameraSubject*, unsigned int, SlCameraInfo&, float, const SlCameraComponentRubberNeckDef&);  // 0x004D9A60

    // Guessed: the names. m_state: off, blending to the look back, looking back, blending back.
    enum
    {
        kState_Off = 0,
        kState_BlendIn = 1,
        kState_LookingBack = 2,
        kState_BlendOut = 3
    };

    unsigned int m_lookingBack; // +0x0
    int m_state; // +0x4
    float m_time; // +0x8
    char m_unknownC[0x4]; // up to the class size 0x10
};

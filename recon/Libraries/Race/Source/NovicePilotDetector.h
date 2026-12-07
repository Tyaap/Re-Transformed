#pragma once
#include "ServiceBase.h"

class NovicePilotDetectorSetup;
class Racer;
class SlXMLAttribute;

class NovicePilotDetector : public ServiceBase
{
public:
    virtual ~NovicePilotDetector(); // 0x008B76D0
    virtual void InitialiseService(); // 0x008B6FE0
    virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer *>(value); } // 0x00609E60
    virtual void UpdateService(float); // 0x008B77F0

    enum State { State_Inactive, State_DetectingInvertY, State_ChooseInvertY, State_DetectingFlightAssist, State_ChooseResetY, State_ChooseFlightAssist, State_Done };  // guessed names, in the order of the states' update functions
    void SwitchState(State state);  // no PC copy (in line at every call)
    void SetInvertY(unsigned int yes);  // no PC copy
    void SetRevertY(unsigned int yes);  // no PC copy
    void SetFlightAssist(unsigned int yes);  // no PC copy
    void SetFlightAssistInfo();  // no PC copy

    void WaitForPlane(float);  // 0x008B6E70
    void Finish(float);  // 0x008B6ED0
    void UpdateState_ChooseInvertY(float);  // 0x008B70B0
    void UpdateState_ChooseResetY(float);  // 0x008B7240 [fp-callees]
    void UpdateState_ChooseFlightAssist(float);  // 0x008B7310 [fp-callees]
    int MeasureWindow(float, float, int&, int&);  // 0x008B7520
    static void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x008B7680
    NovicePilotDetector();  // 0x008B76A0 [file-fp]
    void DetectInvertY(float);  // 0x008B7710
    void DetectFlightAssist(float);  // 0x008B7790

    const NovicePilotDetectorSetup * m_pSetup; // +0x14
    Racer * m_pRacer; // +0x18
    int m_active; // +0x1C
    union { unsigned int m_flags; struct { State m_state : 4; State m_prevState : 4; unsigned int m_stickActive : 1; unsigned int m_invertYes : 1; unsigned int m_invertNo : 1; unsigned int m_resetYes : 1; unsigned int m_resetNo : 1; unsigned int m_assistYes : 1; unsigned int m_assistNo : 1; unsigned int m_hardNoticed : 1; unsigned int m_invertAsked : 1; unsigned int m_resetAsked : 1; unsigned int m_assistAsked : 1; }; }; // +0x20
    float m_elapsed; // +0x24
    float m_activeTime; // +0x28
    float m_lastTime; // +0x2C
};

class NovicePilotDetectorFuncs
{
public:
    static void OnDisplayedInvertYChoice(void*, int);  // 0x008B7010
    static void OnDisplayedResetYChoice(void*, int);  // 0x008B7040
    static void OnDisplayedFlightAssistChoice(void*, int);  // 0x008B7070
    static void OnDisplayedFlightAssistInfo(void*, int);  // 0x008B70A0
};

class NovicePilotDetectorSetup
{
public:
    static NovicePilotDetectorSetup m_defaultSetup;  // 0x00BB047C
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B6F10

    float m_stickInputThreshold; // +0x0
    float m_inputDetectionDuration; // +0x4
    float m_percentThresholdInvertY; // +0x8
    float m_percentThresholdFlightAssist; // +0xC
};

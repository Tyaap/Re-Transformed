#pragma once
#include "ServiceBase.h"

class Racer;

class TransformButton : public ServiceBase
{
public:
    virtual ~TransformButton(); // 0x007BB8A0
    virtual void InitialiseService(); // 0x0075B850
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x007BB8E0
    virtual void Render(); // 0x007BB920

    void DoSlowdown();  // no PC copy (in line in DoTransform)

    void RequestPrompt(unsigned int);  // 0x007BB760
    bool DoTransform();  // 0x007BB780
    TransformButton();  // 0x007BB880 [file-fp]

    Racer * m_pRacer; // +0x14
    unsigned int m_target; // +0x18
    float m_timer; // +0x1C
    char m_pending; // +0x20
};

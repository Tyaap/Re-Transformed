#pragma once
#include "HUDTextObject.h"
#include "HUDObject.h"
#include "Libraries/Race/Source/HUDObjectID.h"

class Racer;

namespace HUD {
class HUDObject_GMShinobi : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMShinobi(); // 0x00715A70
    virtual void Reset() override; // 0x00715970
    virtual void Update(float) override; // 0x00715AB0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    void InternalReset();  // 0x00715910
    HUDObject_GMShinobi(unsigned int);  // 0x00715980
    void SetShinobiIDs(int, int);  // 0x00715C40 [scored]
    void SetTexture(HUD::ObjectID, Racer*);  // 0x007161B0 [scored]

    CSizedStringGen m_positionText; // +0x2C
    HUD::HUDTextObject m_leftScore; // +0x40
    HUD::HUDTextObject m_rightScore; // +0x58
    float m_countTimer; // +0x70
    int m_racer; // +0x74
    int m_shownCount; // +0x78
    int m_shownScore; // +0x7C
    int m_lastScore; // +0x80
    int m_lastIndex; // +0x84
    int m_flashCount; // +0x88
    int m_flashTimer; // +0x8C
    int m_isVisible; // +0x90
};
}

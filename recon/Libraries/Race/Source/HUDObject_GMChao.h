#pragma once
#include "HUDTextObject.h"
#include "HUDObject.h"
#include "HUDObjectID.h"

class Racer;

namespace HUD
{
class HUDObject_GMChao : public HUD::HUDObject
{
public:
	virtual ~HUDObject_GMChao(); // 0x00716170
	virtual void Reset() override; // 0x00715F90
	virtual void Update(float) override; // 0x007168C0
	virtual void StartTransition(unsigned int) {} // 0x0068CB30
	virtual void Hide(unsigned int) override; // 0x00715FF0
	virtual void Show(unsigned int) override; // 0x00716010

	HUDObject_GMChao(unsigned int index);  // 0x00716030
	void SetIDs(int racerIndex, int rivalIndex, int, int mode);  // 0x00716200
	void SetTexture(HUD::ObjectID object, Racer* racer);  // 0x007161B0 folded into HUD::HUDObject_GMShinobi::SetTexture

	CSizedStringGen m_positionText; // +0x2C
	HUD::HUDTextObject m_leftScore; // +0x40
	HUD::HUDTextObject m_rightScore; // +0x58
	float m_countTimer; // +0x70
	int m_leftRacer; // +0x74
	int m_leftPosition; // +0x78
	int m_leftValue; // +0x7C
	int m_rightRacer; // +0x80
	int m_rightPosition; // +0x84
	int m_rightValue; // +0x88
	int m_visible; // +0x8C
	int m_refresh; // +0x90
};
}

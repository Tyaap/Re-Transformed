#pragma once
#include "HUDObject.h"

namespace HUD
{
class HUDObject_GMBadnickHealth : public HUD::HUDObject
{
public:
	virtual void Reset() override; // 0x007185F0
	virtual void Update(float) override; // 0x00719210
	virtual void StartTransition(unsigned int) {} // 0x0068CB30

	void SetBarSize(float size);  // 0x007185E0 folded into HUDObject_GMPlayerHealth::SetBarSize on PC
	HUDObject_GMBadnickHealth(unsigned int index);  // 0x00718DC0
	void SetIcon(unsigned int texture);  // 0x00718E10
	void SetRgb(unsigned int colour);  // 0x00718E40

	float m_barSize; // +0x2C
	float m_lastBarSize; // +0x30
	float m_flashTime; // +0x34
	float m_time; // +0x38
};
}

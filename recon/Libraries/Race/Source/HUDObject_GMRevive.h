#pragma once
#include "HUDObject.h"

namespace HUD
{
class HUDObject_GMRevive : public HUD::HUDObject
{
public:
	virtual void Reset() override; // 0x00714540
	virtual void Update(float) override; // 0x007168C0

	HUDObject_GMRevive(unsigned int index);  // 0x00718520
	void ShowObject();  // 0x00718560
	void HideObject();  // 0x007185A0
};
}

#pragma once
#include "HUDObject.h"

namespace HUD
{
class HUDObject_StarBar : public HUD::HUDObject
{
public:
	virtual void Reset() override; // 0x0071AF10
	virtual void Update(float) override; // 0x0071B580
	virtual void Show(unsigned int) override; // 0x0071AF40

	HUDObject_StarBar(unsigned int index);  // 0x0071AF80
	void EnableStarPower();  // 0x0071AFE0
	void ActivateStarPower(float duration);  // 0x0071B100
	void DeactivateStarPower();  // 0x0071B210
	void FireAllStar();  // 0x0071B2C0
	void ReloadAllStar();  // 0x0071B320

	unsigned int m_starPowerActive; // +0x2C
	float m_fStarPowerTimeLeft; // +0x30
	float m_fStarPowerDuration; // +0x34
	char m_unknown38[0x4];
	int m_bHidePartsPending; // +0x3C
	unsigned int m_shownStars; // +0x40
	float m_lastValue; // +0x44
};
}

namespace HUD
{
class HUDObject_ModThing : public HUD::HUDObject
{
public:
	virtual void Reset() override; // 0x0071AF60
	virtual void Update(float) override; // 0x007168C0

	HUDObject_ModThing(unsigned int index);  // 0x0071B390
	void EnableModGroup(unsigned int enable);  // 0x0071B3D0
	void WakeModGroup(unsigned int wake);  // 0x0071B430
	void SetModGroupTexture(unsigned int texture);  // 0x0071B4E0
	void SetModIconVisible(unsigned int visible);  // 0x0071B510

	int m_modGroupEnabled; // +0x2C
};
}

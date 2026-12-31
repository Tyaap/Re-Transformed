#pragma once
#include "HUDObject.h"

namespace HUD
{
// Guessed: the names (behaviour). The central text string in m_eState; no code stores or tests 0 or 1; 2 is the showing state.
enum CentralTextState
{
	CentralTextState_Showing = 2,  // ShowString; the on animation plays
	CentralTextState_Shown = 3,  // held for m_fDisplayTime
	CentralTextState_Hiding = 4,  // HideString; the off animation plays
	CentralTextState_Hide = 5,  // Update hides the object
};

class HUDObject_GMCentralTextString : public HUD::HUDObject
{
public:
	virtual void Reset() override; // 0x00714540
	virtual void Update(float) override; // 0x00718440
	virtual void StartTransition(unsigned int) {} // 0x0068CB30

	HUDObject_GMCentralTextString(unsigned int index);  // 0x00718290
	void ShowString();  // 0x00718310
	void HideString();  // 0x00718380
	void SetText(unsigned int textId, float displayTime);  // 0x007183C0
	int IsFinished();  // 0x00718410

	HUD::CentralTextState m_eState; // +0x2C
	float m_fDisplayTime; // +0x30
};
}

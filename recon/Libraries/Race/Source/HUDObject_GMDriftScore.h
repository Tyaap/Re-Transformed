#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD
{
class HUDObject_GMDriftScore : public HUD::HUDObject
{
public:
	virtual ~HUDObject_GMDriftScore(); // 0x00717620
	virtual void Reset() override; // 0x007174A0
	virtual void Update(float) override; // 0x007176E0
	virtual void StartTransition(unsigned int) {} // 0x0068CB30

	void SetBarSize(float score, int multiplier);  // 0x007174D0
	void SetTimer(float score, float fadeTime);  // 0x00717510
	HUDObject_GMDriftScore(unsigned int index);  // 0x00717530

	float m_score; // +0x2C
	unsigned int m_scoreId; // +0x30
	float m_fadeTime; // +0x34
	CSizedStringGen m_text; // +0x38
};
}

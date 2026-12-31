#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD
{
class HUDObject_GMVersusScore : public HUD::HUDObject
{
public:
	virtual ~HUDObject_GMVersusScore(); // 0x00716B30
	virtual void Reset() override; // 0x00716890
	virtual void Update(float) override; // 0x007168C0
	virtual void StartTransition(unsigned int) {} // 0x0068CB30

	void swapFaceLoser(unsigned int slot, unsigned int racer);  // 0x007168F0
	void swapFace(unsigned int slot, unsigned int racer);  // 0x007169A0
	HUDObject_GMVersusScore(unsigned int index);  // 0x00716A60
	void SetOpponent(int wins, unsigned int total);  // 0x00716BF0
	void SetLives(int lives, int opponentLives);  // 0x00716E70

	int m_wins; // +0x2C
	CSizedStringGen m_text; // +0x30
};
}

unsigned int VersusGetFaceHash(unsigned int racer);  // 0x00716860

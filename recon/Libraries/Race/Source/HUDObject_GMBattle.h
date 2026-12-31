#pragma once
#include "SlCore/Common/SlColour.h"
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD
{
class HUDObject_GMBattle : public HUD::HUDObject
{
public:
	virtual ~HUDObject_GMBattle(); // 0x007138B0
	virtual void Reset() override; // 0x00713C20
	virtual void Update(float) override; // 0x00713C30
	virtual void StartTransition(unsigned int) override; // 0x00713860
	virtual void OnTransitionOnStart() override; // 0x00713CF0

	void SetRacerIcon(unsigned int texture);  // 0x007138F0
	void SetLap(unsigned int lap);  // 0x00713920
	void SetPosition(unsigned int position);  // 0x007139D0
	void InternalReset();  // 0x00713B80
	static SlColour<0, 1, 2, 3> GetHealthColourFromRatio(float ratio, unsigned int tinted);  // 0x00713F50
	HUDObject_GMBattle(unsigned int index);  // 0x00713F90
	void SetLives(unsigned int lives, unsigned int maxLives, unsigned int asBar, unsigned int blink, unsigned int ghost);  // 0x007140A0

	unsigned int m_lives; // +0x2C
	float m_blinkTimers[3]; // +0x30
	int m_lifeBlinks[3]; // +0x3C
	int m_forceRefresh; // +0x48
	unsigned int m_ghost; // +0x4C
	int m_positionDirty; // +0x50
	unsigned int m_position; // +0x54
	CSizedStringGen m_positionText; // +0x58
	int m_dirty; // +0x6C
	unsigned int m_value; // +0x70
	CSizedStringGen m_lapText; // +0x74
};
}

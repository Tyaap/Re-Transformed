#pragma once
#include "cFrontEndScene.h"

class cLoadingScreen : public cFrontEndScene
{
public:
	virtual ~cLoadingScreen(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00754DE0
	virtual void Update() override; // 0x008DCDE0
	virtual void PostUpdate() override; // 0x00754DE0
	virtual void ClearData() override; // 0x008DA7A0
	virtual void Finish() override; // 0x008DA460

	cLoadingScreen();  // 0x008DA1A0
	void ClearSlots();  // 0x008DA1D0
	void KillAllFrontend();  // 0x008DA590
	void DefaultLoadingScreen();  // 0x008DAA60
	void FruitMachineLoadingScreen();  // 0x008DAB70
	static void OverrideTAInfoOffline();  // 0x008DAE40
	void OverrideTAInfoMixed();  // 0x008DB550
	void FillOutWorldTourTimeAttackLoadingScreen();  // 0x008DC1F0
	void WorldTourTimeAttackLoadingScreen();  // 0x008DCAB0

	char m_unknown1C[0x38];
	unsigned char m_frontEndKilled; // +0x54
};

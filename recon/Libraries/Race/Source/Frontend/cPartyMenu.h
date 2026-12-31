#pragma once
#include "cFrontEndScene.h"

class cPartyMenu : public cFrontEndScene
{
public:
	virtual ~cPartyMenu(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00754DE0
	virtual void Update() override; // 0x00867150
	virtual void PostUpdate() override; // 0x00754DE0
	virtual void Finish() override; // 0x0075B850

	static bool m_Disabled;  // 0x00C52918
	static bool m_bCheckPartyMinigamePlayers;  // 0x00C52919
	static bool m_bDoingPartyMinigamePopup;  // 0x00C5291A
	static bool m_bQuitPartyMenu;  // 0x00C5291B

	cPartyMenu();  // 0x008670A0
	void UpdateControllerChanges();  // 0x008670E0

	unsigned char m_noFriendsButton; // +0x1C
	unsigned char m_unknown1D; // +0x1D
	unsigned int m_padMask; // +0x20
	int m_signingIn; // +0x24
	static bool m_bDoingPadChangedPopup;  // 0x00C5291C
};

#pragma once
// SumoPlatform_Platform (hand-written; the generator includes it for the class): the platform's Steam state, 0x34 bytes,
// made by SumoPlatform::PreInit. The class name is from the RTTI of its overlay callback
// (CCallback<SumoPlatform_Platform, GameOverlayActivated_t>); the member names are descriptive. The constructor clears
// the words and registers the overlay callback; SumoPlatform::Shutdown destroys it in place (the callback's destructor)
// and frees it.
#include "steam_api.h"

struct GameOverlayActivated_t;

class SumoPlatform_Platform
{
public:
	SumoPlatform_Platform();

	// the overlay shown or hidden (0x0048D650)
	void OnGameOverlayActivated(GameOverlayActivated_t* activated);

	int m_online;                                       // +0x00: 1 when Steam reports the user logged on
	int m_signInUI;                                     // +0x04: the online sign in requested (ShowSignInUI)
	int m_signingIn;                                    // +0x08: a sign in (the system interface) in progress
	int m_signInResult;                                 // +0x0C: 1 for a successful sign in
	int m_unknown10;                                   // +0x10
	int m_threadParam;                                  // +0x14: the platform thread's last creation parameter
	CCallback<SumoPlatform_Platform, GameOverlayActivated_t, false> m_overlayCallback;   // +0x18
	int m_steamInitialised;                                     // +0x2C: SteamAPI_Init() at PreInit
	int m_overlayActive;                                // +0x30: the Steam overlay is up
};

#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlDirectInput.h"
#include "SlKeyboard.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

class SlKeyboard_Platform : public SlKeyboard
{
public:
	SlStringT<char> GetKeyFriendlyName(unsigned int key) const;  // 0x006175E0
	SlKeyboard_Platform();  // 0x00617060
	void Open();  // 0x00617210
	void Close();  // 0x00617250
	void ResetStates();  // 0x00617280
	const char* GetClassName() const;  // 0x00617290
	void ProcessKeys();  // 0x006172E0
	int Init(const void* instanceIn);  // 0x00617380
	void Update();  // 0x00617530

	IDirectInputDevice8A* m_pDevice; // +0x980
	unsigned char m_keyState[256]; // +0x984
};

// Not in the original: a test run's key (tests\run_game_tests.ps1, set by the game): when set and it returns a key
// (0..255, the keyboard's own key numbers) that key reads as held at every keyboard read (ProcessKeys), the real
// keys as they are. 0: none, as the original.
extern int (*g_SlKeyboard_Platform_testHeldKey)();

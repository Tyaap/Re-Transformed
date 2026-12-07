#pragma once
// Hand-written: one of HUDSetup's four tablet debug toggles (ShowTouchSetup, ShowTiltSetup, HideTiltUI, ShowTiltAndTouchSetup;
// PC only). The exposed flag is the low byte of the first word; each word is the parameter of two of the layout messages every
// HUD instance gets (HUDSetup_RefreshTabletLayout: the word after the first for 0x33 and 0x31, the first for 0x32 and 0x30).
// Known: the offsets and the constructor's words (HUDSetup ctor). Guessed: the names.
struct HUDSetupToggle
{
	union
	{
		char m_on;                    // +0x0
		unsigned int m_messageWord;   // +0x0
	};
	unsigned int m_messageWord2;      // +0x4
};

#ifdef __cplusplus
typedef char HUDSetupToggle_SizeCheck[sizeof(HUDSetupToggle) == 0x8 ? 1 : -1];
#endif

#pragma once
// A sound of a DynamicSoundBank (its list, 12 bytes each, the count): the Wwise event id, the event's name (printed
// when it loads / unloads) and its state. Guessed: the names; the states from the bank's functions (0 not loaded, 1
// loading, 2 loaded, 3 unloading). Guessed: the names (behaviour). The load state of a dynamic sound bank sound, in
// m_state.
enum DynamicSoundBankSoundState
{
	DynamicSoundBankSoundState_NotLoaded = 0,
	DynamicSoundBankSoundState_Loading = 1,
	DynamicSoundBankSoundState_Loaded = 2,
	DynamicSoundBankSoundState_Unloading = 3,
};

struct DynamicSoundBankSound
{
	unsigned int m_eventId; // +0x00
	const char* m_pName; // +0x04
	DynamicSoundBankSoundState m_state; // +0x08
};

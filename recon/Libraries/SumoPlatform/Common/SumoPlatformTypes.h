#pragma once
// Hand-written. An entry of SumoPlatform's platform event listeners (+0x1C, a vector guarded by
// the platform's lock at +0): the function called on a platform event and its user data.
// SeMemoryCardManager::OnOpen adds one (an empty function, nothing to do on the PC).
//
// Guessed: the names. Not verified against the running game.
struct SumoPlatformListener
{
	void (*function)(int event, void* data, void* user);   // +0x00 (SumoPlatformEvent, void*, void*)
	void* user;             // +0x04
};

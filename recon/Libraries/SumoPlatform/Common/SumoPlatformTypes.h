#pragma once
// An entry of SumoPlatform's platform event listeners (a vector guarded by the platform's lock at +0): the function
// called on a platform event and its user data. SeMemoryCardManager::OnOpen adds one.
//
// Guessed: the names.
struct SumoPlatformListener
{
	void (*function)(int event, void* data, void* user); // +0x00 (SumoPlatformEvent, void*, void*)
	void* user; // +0x04
};

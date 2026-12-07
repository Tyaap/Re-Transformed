#pragma once
// Hand-written: one of the sound input manager's four input slots (SoundInputMgrBase +0x4, 8 bytes
// each). The first word is the registered input (SoundInput::InputOn takes a free slot, InputOff
// clears its own); the second word is only read (SoundInputMgrBase::GetMicDeviceID) and cleared
// (SoundInputMgrBase::Initialize). Not verified against the running game; the names are assumed.
class SoundInput;

struct SoundInputSlot
{
	SoundInput* m_pInput;     // +0x0
	int m_data;                 // +0x4
};

#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlInputDevice.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

class SlKeyboard : public SlInputDevice
{
public:
	virtual void Open();  // 0x0075B850
	virtual void Close();  // 0x0075B850
	virtual unsigned int GetType() { return SlInputDeviceType_Keyboard; }
	virtual void SetDefaultRemapTable() {}
	virtual unsigned int GetKeyPressed(unsigned int channel, unsigned int key) const;  // 0x006174A0
	virtual unsigned int GetKeyHeld(unsigned int channel, unsigned int key) const;  // 0x006174D0
	virtual SlStringT<char> GetDeviceFriendlyName() const; // 0x0061A140
	virtual SlStringT<char> GetKeyFriendlyName(unsigned int key) const;  // slot 16, 0x0061A180 (SlKeyboard_Platform: 0x006175E0)
	unsigned int GetKeyWord(unsigned int channel, unsigned int key) const;  // 0x006111D0
	void Remove(bool all);  // 0x0061AF10
	~SlKeyboard();  // 0x0061AF70
	const char* GetClassName() const;  // 0x0061B010
	void Add();  // 0x0061B020
	void Update();  // 0x0061B060
	void ResetState(unsigned int channel);  // 0x0061B340
	void SetFocusChannel(unsigned int channel);  // 0x0061B450
	void ResetStates();  // 0x0061B4E0
	SlKeyboard();  // 0x0061B630
	unsigned int GetKeyReleased(unsigned int channel, unsigned int key) const  // 0x0075B820
	{
		return m_pKeyboardRecords[GetCleanedFocusChannelRead(channel)].m_released[key];
	}

	unsigned int m_pressedSinceFocus[256]; // +0x580
};

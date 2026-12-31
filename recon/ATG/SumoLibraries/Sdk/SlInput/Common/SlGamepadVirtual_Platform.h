#pragma once
#include "SlGamepadMapping.h"
#include "SlGamepad.h"

class SlTouchPad;
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

class SlGamepadVirtual_Platform : public SlGamepad
{
public:
	SlTouchPad* GetTouchPad(int index) const  // 0x00611130
	{
		if (index >= 0 && index < static_cast<int>(m_touchConnected))
		{
			return m_pTouchPads[index];
		}
		return 0;
	}
	int Init(int index);  // 0x006110D0
	void SetDefaultRemapTable();  // 0x00611100
	void Update();  // 0x00611160
	void ResetStates();  // 0x00611180
	int IsMappedButtonDown(int index);  // 0x00611200
	float GetMappedAnalog(int index);  // 0x006112C0
	void ProcessState();  // 0x006113C0
	int UsesDevice(SlInputDevice* device) const;  // 0x00611630
	void ClearMappings();  // 0x00611830
	SlGamepadVirtual_Platform();  // 0x00611940
	const char* GetClassName() const;  // 0x006119E0
	int MapButton(SlInputDevice* device, unsigned int source, unsigned int target, unsigned int kind, int invert);  // 0x00611B20
	int MapAnalog(SlInputDevice* device, unsigned int source, unsigned int target, unsigned int kind, int invert);  // 0x00611C80
	void Open();  // 0x0082AA10
	void Close();  // 0x0082AA10

	std::vector<SlGamepadMapping> m_analogMappings; // +0x598
	std::vector<SlGamepadMapping> m_analogConfigs; // +0x5A8
	int m_index; // +0x5B8
	SlInputDevice* m_pLastUsed; // +0x5BC
	int m_lastUsedIsTouch; // +0x5C0
};

#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

class SlGamepadMenu_Platform : public SlGamepad
{
public:
	SlGamepadMenu_Platform();  // 0x00610820
	void Close();  // 0x00610860
	void SetDefaultRemapTable();  // 0x006108B0
	void SetKeyboard(SlInputDevice* keyboard);  // 0x006108E0
	void SetGamepad(SlInputDevice* gamepad);  // 0x00610B00
	int HasSubPads() const;  // 0x00610C00
	const char* GetClassName() const;  // 0x00610C60
	unsigned int GetType();  // 0x00610C70
	void Open();  // 0x00610CC0
	void Update();  // 0x00610CF0
	void ProcessState();  // 0x00610D80
	void ResetStates();  // 0x00611180

	SlGamepadVirtual_Platform* m_pSubPads[2]; // +0x598
	unsigned int m_subPadActive[2]; // +0x5A0
	unsigned int m_lastUsed; // +0x5A8
	unsigned int m_type; // +0x5AC
};

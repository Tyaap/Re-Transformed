#include "SlGamepad.h"
#include "SlGamepadTouchTilt_Platform.h"
#include "SlGamepadVirtual_Platform.h"
#include "SlInputDevice.h"
#include "SlKeyboard.h"
#include "SlTouchPad_Platform.h"
#include "SlInputDevices.h"
#include "SlKeyboardRecord.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPadChannelState.h"
#include "SlInput.h"
#include <new>
#include <vector>
#include <string.h>

namespace
{
	typedef std::vector<SlGamepadMapping> MappingVector;
}

SlInputRemap g_SlGamepadMenu_ButtonPairs[12] = { 1, 1, 2, 2, 4, 4, 8, 8, 0x10, 0x10, 0x20, 0x20, 0x40, 0x40, 0x80, 0x80, 0x100, 0x4000, 0x200, 0x400, 0x400, 0x1000, 0x800, 0x100 }; // 0x00B14840
SlInputRemap g_SlGamepadMenu_AnalogPairs[10] = { 0, 14, 1, 16, 2, 0, 3, 1, 4, 3, 5, 4, 6, 10, 7, 11, 8, 12, 9, 13 }; // 0x00B148A0
SlInputAnalogConfig g_SlGamepadMenu_AnalogConfigs[10] =
{
	0xE, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0x10, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	1, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	3, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	4, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0xA, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0xB, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0xC, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0xD, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
}; // 0x00B148F0
SlInputRemap g_SlGamepadVirtual_ButtonPairs[16] = { 1, 1, 2, 2, 4, 4, 8, 8, 0x10, 0x400, 0x20, 0x800, 0x40, 0x1000, 0x80, 0x2000, 0x100, 0x4000, 0x200, 0x8000, 0x400, 0x100, 0x800, 0x200, 0x1000, 0x10, 0x2000, 0x20, 0x4000, 0x40, 0x8000, 0x80 }; // 0x00B14990
SlInputRemap g_SlGamepadVirtual_AnalogPairs[6] = { 0, 14, 1, 16, 2, 0, 3, 1, 4, 3, 5, 4 }; // 0x00B14A10
SlInputAnalogConfig g_SlGamepadVirtual_AnalogConfigs[6] =
{
	0xE, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0x10, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	1, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	3, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	4, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
}; // 0x00B14A40

// the menu gamepad
SlGamepadMenu_Platform::SlGamepadMenu_Platform()
{
	m_lastUsed = 0;
	m_type = 0;
	m_pSubPads[0] = 0;
	m_subPadActive[0] = 0;
	m_pSubPads[1] = 0;
	m_subPadActive[1] = 0;
}

// both sub-pads closed and deleted
void SlGamepadMenu_Platform::Close()
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		SlGamepadVirtual_Platform*& pad = m_pSubPads[i];
		if (pad != 0)
		{
			pad->Close();
			if (pad != 0)
			{
				delete pad;
			}
			pad = 0;
		}
	}
	SlGamepad::Close();
}

void SlGamepadMenu_Platform::SetDefaultRemapTable()
{
	SlInputDevice::SetRemapTable(12, g_SlGamepadMenu_ButtonPairs, 10, g_SlGamepadMenu_AnalogPairs);
	SlInputDevice::SetAnalogConfig(10, g_SlGamepadMenu_AnalogConfigs);
}

// the keyboard behind the menus (none: no keyboard pad)
void SlGamepadMenu_Platform::SetKeyboard(SlInputDevice* keyboard)
{
	if (m_pSubPads[1] != 0)
	{
		m_pSubPads[1]->Close();
		if (m_pSubPads[1] != 0)
		{
			delete m_pSubPads[1];
		}
		m_pSubPads[1] = 0;
		m_subPadActive[1] = 0;
	}
	if (keyboard == 0)
	{
		return;
	}
	m_subPadActive[1] = 1;
	m_pSubPads[1] = new SlGamepadVirtual_Platform();
	m_pSubPads[1]->Open();
	m_pSubPads[1]->ClearMappings();
	m_pSubPads[1]->MapButton(keyboard, 0x2C, 4, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x28, 0xC, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x58, 0xC, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x28, 0xC, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x2B, 0xD, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x3A, 0xE, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x29, 0xF, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x2A, 0xF, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x52, 0, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x51, 1, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x50, 2, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x4F, 3, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x64, 6, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x3B, 8, 1, 0);
	m_pSubPads[1]->MapButton(keyboard, 0x10, 10, 1, 0);
	m_pSubPads[1]->SetDefaultRemapTable();
}

// the pad behind the menus (none: no pad)
void SlGamepadMenu_Platform::SetGamepad(SlInputDevice* gamepad)
{
	if (m_pSubPads[0] != 0)
	{
		m_pSubPads[0]->Close();
		if (m_pSubPads[0] != 0)
		{
			delete m_pSubPads[0];
		}
		m_pSubPads[0] = 0;
		m_subPadActive[0] = 0;
	}
	if (gamepad == 0)
	{
		return;
	}
	m_pSubPads[0] = new SlGamepadVirtual_Platform();
	m_pSubPads[0]->Open();
	SlGamepadVirtual_SetGamepadDefaults(m_pSubPads[0], gamepad);
	m_pSubPads[0]->SetDefaultRemapTable();
	m_subPadActive[0] = 1;
}

int SlGamepadMenu_Platform::HasSubPads() const
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		if (m_pSubPads[i] != 0)
		{
			return 1;
		}
	}
	return 0;
}

const char* SlGamepadMenu_Platform::GetClassName() const
{
	return "SlGamepadMenu_Platform";
}

unsigned int SlGamepadMenu_Platform::GetType()
{
	return m_type;
}

void SlGamepadMenu_Platform::Open()
{
	m_present = 1;
	SetDefaultRemapTable();
	m_touchConnected = 1;
	m_pTouchPads[0] = g_SlInput_Platform_touchPad;
	SlGamepad::Open();
}

// the sub-pads updated, then the menu state; a touch on the touch pad (its first event count) reads as type 5
void SlGamepadMenu_Platform::Update()
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		SlGamepadVirtual_Platform* const pad = m_pSubPads[i];
		if (pad != 0)
		{
			pad->Update();
		}
	}
	ProcessState();
	SlTouchPad* const touch = m_pTouchPads[0];
	if (touch != 0 && touch->m_eventCounts[0] != 0)
	{
		m_lastUsed = SlInputDeviceType_Touch;
	}
	SlGamepad::Update();
}

void SlGamepadMenu_Platform::ResetStates()
{
	SlGamepad::ResetStates();
}

void SlGamepadMenu_Platform::ProcessState()
{
	float analogs[32];
	memset(analogs, 0, sizeof(analogs));
	SetFocusChannel(SlInput::ms_uCurrentFocusChannel);
	unsigned int menuButtons = 0;
	for (unsigned int i = 0; i < 2; ++i)
	{
		if (m_pSubPads[i] == 0 || m_subPadActive[i] == 0)
		{
			continue;
		}
		const unsigned int before = menuButtons;
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadUp) != 0 ||
			m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_analogs[1] > 0.5f)
		{
			menuButtons |= SlGamepadButton_DPadUp;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadDown) != 0 ||
			m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_analogs[1] < -0.5f)
		{
			menuButtons |= SlGamepadButton_DPadDown;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadLeft) != 0 ||
			m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_analogs[0] < -0.5f)
		{
			menuButtons |= SlGamepadButton_DPadLeft;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadRight) != 0 ||
			m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_analogs[0] > 0.5f)
		{
			menuButtons |= SlGamepadButton_DPadRight;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_A) != 0)
		{
			menuButtons |= SlGamepadButton_A;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_B) != 0)
		{
			menuButtons |= SlGamepadButton_B;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_RightShoulder) != 0)
		{
			menuButtons |= SlGamepadButton_LeftThumb;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_X) != 0)
		{
			menuButtons |= SlGamepadButton_X;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_Y) != 0)
		{
			menuButtons |= SlGamepadButton_Y;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_LeftShoulder) != 0)
		{
			menuButtons |= SlGamepadButton_Start;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_Start) != 0)
		{
			menuButtons |= SlGamepadButton_RightThumb;
		}
		if ((m_pSubPads[i]->m_pPadChannels[m_pSubPads[i]->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_LeftThumb) != 0)
		{
			menuButtons |= SlGamepadButton_Back;
		}
		if (menuButtons != before)
		{
			switch (i)
			{
			case 0:
				m_lastUsed = SlInputDeviceType_Gamepad;
				break;
			case 1:
				m_lastUsed = SlInputDeviceType_Keyboard;
				break;
			}
		}
	}
	SlGamepad::SetState(menuButtons, analogs);
}

int SlGamepadVirtual_Platform::Init(int index)
{
	m_index = index;
	m_present = 1;
	m_pLastUsed = 0;
	Add();
	return 1;
}

void SlGamepadVirtual_Platform::SetDefaultRemapTable()
{
	SlInputDevice::SetRemapTable(16, g_SlGamepadVirtual_ButtonPairs, 6, g_SlGamepadVirtual_AnalogPairs);
	SlInputDevice::SetAnalogConfig(6, g_SlGamepadVirtual_AnalogConfigs);
}

void SlGamepadVirtual_Platform::Update()
{
	ProcessState();
	SlGamepad::Update();
}

void SlGamepadVirtual_Platform::ResetStates()
{
	SlGamepad::ResetStates();
}

void SlGamepadVirtual_Platform::Open()
{
	SlGamepad::Open();
}

void SlGamepadVirtual_Platform::Close()
{
	SlGamepad::Close();
}

// a keyboard's key down word on a channel
unsigned int SlKeyboard::GetKeyWord(unsigned int channel, unsigned int key) const
{
	return m_pKeyboardRecords[GetCleanedFocusChannelRead(channel)].m_down[key];
}

// a button mapping down: a key held, a pad button bit, or a pad analog over half way
int SlGamepadVirtual_Platform::IsMappedButtonDown(int index)
{
	const unsigned int kind = m_analogConfigs[index].m_kind;
	SlInputDevice* const device = m_analogConfigs[index].m_device;
	const unsigned int source = m_analogConfigs[index].m_source;
	if (device != 0)
	{
		switch (device->GetType())
		{
		case SlInputDeviceType_Keyboard:
			return static_cast<SlKeyboard*>(device)->GetKeyWord(10, source) != 0;
		case SlInputDeviceType_Gamepad:
		{
			const SlPadChannelState& state = device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)];
			if (kind != 0)
			{
				if ((state.m_held & source) != 0)
				{
					return 1;
				}
			}
			else if (state.m_analogs[source] > 0.5f)
			{
				return 1;
			}
			break;
		}
		}
	}
	return 0;
}

// an analog mapping's value: a key or pad button as 0 / 1, or a pad analog (negated with invert),
// never below 0
float SlGamepadVirtual_Platform::GetMappedAnalog(int index)
{
	float result = 0.0f;
	const unsigned int kind = m_analogMappings[index].m_kind;
	const int invert = m_analogMappings[index].m_invert;
	SlInputDevice* const device = m_analogMappings[index].m_device;
	const unsigned int source = m_analogMappings[index].m_source;
	if (device != 0)
	{
		switch (device->GetType())
		{
		case SlInputDeviceType_Keyboard:
			return static_cast<SlKeyboard*>(device)->GetKeyWord(10, source) != 0 ? 1.0f : 0.0f;
		case SlInputDeviceType_Gamepad:
		{
			const SlPadChannelState& state = device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)];
			if (kind != 0)
			{
				return (state.m_held & source) != 0 ? 1.0f : 0.0f;
			}
			float value = state.m_analogs[source];
			if (invert != 0)
			{
				value = -value;
			}
			if (value >= 0.0f)
			{
				result = value;
			}
			break;
		}
		}
	}
	return result;
}

void SlGamepadVirtual_Platform::ProcessState()
{
	float analogs[32];
	memset(analogs, 0, sizeof(analogs));
	unsigned int buttons = 0;
	for (unsigned int i = 0; i < m_analogConfigs.size(); ++i)
	{
		if (IsMappedButtonDown(i) != 0)
		{
			m_pLastUsed = m_analogConfigs[i].m_device;
			m_lastUsedIsTouch = 0;
			buttons |= 1u << (m_analogConfigs[i].m_target & 0x1F);
		}
	}
	float values[10] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	for (unsigned int i = 0; i < m_analogMappings.size(); ++i)
	{
		float value = GetMappedAnalog(i);
		if (value > 0.3f)
		{
			m_pLastUsed = m_analogMappings[i].m_device;
			m_lastUsedIsTouch = 0;
		}
		float& target = values[m_analogMappings[i].m_target];
		if (value < target)
		{
			value = target;
		}
		target = value;
	}
	if (g_pTouchScreenDevice != 0)
	{
		const SlTouchPad* const tilt = g_pTouchScreenDevice->m_touchConnected != 0 ? g_pTouchScreenDevice->m_pTouchPads[0] : 0;
		if (tilt != 0 && tilt->m_eventCounts[0] != 0)  // not in the original: the null test
		{
			m_pLastUsed = g_pTouchScreenDevice;
			m_lastUsedIsTouch = 1;
		}
	}
	analogs[0] = values[8];
	analogs[1] = values[9];
	analogs[2] = values[1] - values[0];
	analogs[3] = values[2] - values[3];
	analogs[4] = values[5] - values[4];
	analogs[5] = values[6] - values[7];
	SlGamepad::SetState(buttons, analogs);
}

int SlGamepadVirtual_Platform::UsesDevice(SlInputDevice* device) const
{
	for (MappingVector::const_iterator it = m_analogMappings.begin(); it != m_analogMappings.end(); ++it)
	{
		if (it->m_device == device)
		{
			return 1;
		}
	}
	for (MappingVector::const_iterator it = m_analogConfigs.begin(); it != m_analogConfigs.end(); ++it)
	{
		if (it->m_device == device)
		{
			return 1;
		}
	}
	return 0;
}

void SlGamepadVirtual_Platform::ClearMappings()
{
	m_analogMappings.clear();
	m_analogConfigs.clear();
}

SlGamepadVirtual_Platform::SlGamepadVirtual_Platform()
{
	m_index = -1;
	m_lastUsedIsTouch = 0;
	m_analogMappings.clear();
	m_analogConfigs.clear();
}

const char* SlGamepadVirtual_Platform::GetClassName() const
{
	return "SlGamepadVirtual_Platform";
}

int SlGamepadVirtual_Platform::MapButton(SlInputDevice* device, unsigned int source, unsigned int target, unsigned int kind, int invert)
{
	if (device == 0)
	{
		for (unsigned int i = 0; i < m_analogConfigs.size(); ++i)
		{
			if (m_analogConfigs[i].m_target == target)
			{
				m_analogConfigs.erase(m_analogConfigs.begin() + i);
				--i;
			}
		}
		return 1;
	}
	for (unsigned int i = 0; i < m_analogConfigs.size(); ++i)
	{
		const SlGamepadMapping& mapping = m_analogConfigs[i];
		if (mapping.m_device == device && mapping.m_source == source && mapping.m_invert == invert)
		{
			m_analogConfigs[i].m_target = target;
			return 1;
		}
	}
	const SlGamepadMapping added = { target, device, source, kind, invert };
	m_analogConfigs.push_back(added);
	return 1;
}

int SlGamepadVirtual_Platform::MapAnalog(SlInputDevice* device, unsigned int source, unsigned int target, unsigned int kind, int invert)
{
	if (device == 0)
	{
		for (unsigned int i = 0; i < m_analogMappings.size(); ++i)
		{
			if (m_analogMappings[i].m_target == target)
			{
				m_analogMappings.erase(m_analogMappings.begin() + i);
				--i;
			}
		}
		return 1;
	}
	for (unsigned int i = 0; i < m_analogMappings.size(); ++i)
	{
		const SlGamepadMapping& mapping = m_analogMappings[i];
		if (mapping.m_device == device && mapping.m_source == source && mapping.m_invert == invert && mapping.m_kind == kind)
		{
			m_analogMappings[i].m_target = target;
			return 1;
		}
	}
	const SlGamepadMapping added = { target, device, source, kind, invert };
	m_analogMappings.push_back(added);
	return 1;
}

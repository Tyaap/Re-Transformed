#pragma once
#include "ControlInputChannel.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "eControlButtonType.h"
#include "eControlFunction.h"

class SlGamepad;
class SlInputDevice;

class ControlScheme
{
public:
	~ControlScheme() {}
	float GetInputAmount(eControlFunction function, SlInputDevice* device, eControlButtonType type, unsigned int) const;  // 0x0075BCB0
	void UpdateTouchTrackers(SlGamepad* pad);  // 0x0075BD00
	ControlScheme();  // 0x0075BE80

	ControlMappingTable m_mappings; // +0x0
	ControlMappingTable m_secondMappings; // +0x1EF0
	SlSingleTouchTracker m_tracker; // +0x3DE0
	SlSingleTouchTracker m_cameraTracker; // +0x3E18
	unsigned int m_leftTouchId; // +0x3E50
	unsigned int m_rightTouchId; // +0x3E54
};

class User;

class ControlSchemeList
{
public:
	void Init_GamePad(unsigned int style);  // 0x0075A2D0
	void SetAltControl1Mappings();  // 0x0075A7A0
	void SetAltControl2Mappings();  // 0x0075A820
	~ControlSchemeList();  // 0x0075BEC0
	ControlSchemeList();  // 0x0075BEE0
	static ControlSchemeList* Get(unsigned int index);  // 0x0075C0E0
	static ControlSchemeList* GetPadSchemeList(SlGamepad* pad, ::User* user);  // 0x0075C200

	ControlScheme m_schemes[3]; // +0x0
	ControlScheme m_extra; // +0xBB08
};

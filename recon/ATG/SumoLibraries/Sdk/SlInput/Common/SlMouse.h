#pragma once
#include "SlMousePosition.h"
#include "SlGamepad.h"

class SlMouse : public SlGamepad
{
public:
	virtual unsigned int GetType() { return SlInputDeviceType_Mouse; }  // slot 8, 0x0052CCC0
	virtual void SetChannelPosition(unsigned int channel, float x, float y); // 0x00616D10
	void Close();  // 0x00619830
	~SlMouse();  // 0x00619840
	void SetFocusChannel(unsigned int channel);  // 0x00619880
	void ResetStates();  // 0x006199B0
	SlMouse();  // 0x00619A00
	void Remove(bool all);  // 0x00619AA0
	void Add();  // 0x00619B00

	SlMousePosition* m_pMousePositions; // +0x598
};

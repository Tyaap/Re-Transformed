#pragma once
#include "HUDQueuedText.h"
#include "HUDObject.h"
#include "SlMemory/Common/SlMemory.h"

namespace HUD { class HUDQueuedTextCallback; }

namespace HUD
{
class HUDObject_PlaceholderText : public HUD::HUDObject
{
public:
	virtual ~HUDObject_PlaceholderText(); // 0x0071A150
	virtual void Reset() override; // 0x0071A1E0
	virtual void Update(float) override; // 0x0071A220

	void QueuePopupString(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data);  // 0x00719FF0
	HUDObject_PlaceholderText(unsigned int viewport);  // 0x0071A0C0

	HUD::HUDQueuedText m_queue; // +0x2C
};
}

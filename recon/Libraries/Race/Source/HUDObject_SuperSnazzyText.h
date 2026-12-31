#pragma once
#include "HUDQueuedText.h"
#include "HUDObject.h"

namespace HUD { class HUDQueuedTextCallback; }

namespace HUD
{
class HUDObject_SuperSnazzyText : public HUD::HUDObject
{
public:
	virtual ~HUDObject_SuperSnazzyText(); // 0x00719A00
	virtual void Reset() override; // 0x00719A90
	virtual void Update(float) override; // 0x00719AD0

	HUDObject_SuperSnazzyText(unsigned int index);  // 0x00719470
	void QueueString(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data);  // 0x007194F0

	HUD::HUDQueuedText m_queue; // +0x2C
};
}

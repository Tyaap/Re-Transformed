#pragma once
#include "HUDQueuedText.h"
#include "HUDObject.h"

namespace HUD
{
class HUDObject_ScoringMoveText : public HUD::HUDObject
{
public:
	virtual ~HUDObject_ScoringMoveText(); // 0x00719620
	virtual void Reset() override; // 0x007196B0
	virtual void Update(float) override; // 0x007196F0

	void QueueString(const char* text, float value);  // 0x00719440
	HUDObject_ScoringMoveText(unsigned int index);  // 0x00719560

	HUD::HUDQueuedText m_queue; // +0x2C
	unsigned int m_alertSound; // +0x194
};
}

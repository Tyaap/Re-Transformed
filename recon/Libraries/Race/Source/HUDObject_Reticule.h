#pragma once
#include "HUDObject.h"

namespace HUD
{
// Guessed: the names (behaviour). The weapon reticule in m_state.
enum ReticuleState
{
	ReticuleState_Idle = 0,
	ReticuleState_Acquiring = 1,
	ReticuleState_Locked = 2,
	ReticuleState_Losing = 3,
	ReticuleState_Cooling = 4,
	ReticuleState_Overheated = 5,
};

class HUDObject_Reticule : public HUD::HUDObject
{
public:
	void SetPosition(float x, float y);  // 0x0071BAF0
	void SetHasTarget(unsigned int hasTarget);  // 0x0071BB20
	void SetOverheating(unsigned int overheating);  // 0x0071BBB0

	HUD::ReticuleState m_state; // +0x2C
	float m_targetX; // +0x30
	float m_targetY; // +0x34
	char m_unknown38[0x4];
	float m_lostTimer; // +0x3C
};
}

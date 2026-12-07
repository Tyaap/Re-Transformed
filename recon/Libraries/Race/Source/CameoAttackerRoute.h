// One attack line of CameoBehaviourAttackerFollowTrack: the two locators it sweeps between, the
// animator locator it moves and a racing line tracker of its own.
#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"

class SeInstanceTransformNode;
class SeInstanceAnimatorLocatorNode;

struct AttackerRoute
{
	AttackerRoute()
	{
		m_pBegin = 0;
		m_pEnd = 0;
		m_pLocator = 0;
	}

	SeInstanceTransformNode* m_pBegin;        // +0x00 "Begin<i>"
	SeInstanceTransformNode* m_pEnd;          // +0x04 "End<i>"
	SeInstanceAnimatorLocatorNode* m_pLocator;// +0x08 "Attack<i>"
	__declspec(align(16)) NavRacingLineTracker m_tracker; // +0x10
};

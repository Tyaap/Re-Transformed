#pragma once
// Hand-written. One item of a debug front-end scene (0x30 bytes; FrontEndManager::SetupScene
// makes the scene's items with new[] and fills them from the scene's worksheet). The game calls it
// Guessed: names (the "SwipeTouch" data value)
enum SwipeTouch
{
    SwipeTouch_None,
    SwipeTouch_Horizontal,
    SwipeTouch_Vertical,
    SwipeTouch_Follow
};

// CollisionInfo (FrontEndManager::Call, Start_Game and the selectors take one).
// Known: the offsets and the constructor's defaults. Guessed: the member names.

class CollisionInfo
{
public:
	// inactive, bound to a swipe, nothing attached (the callback hash is left as it is)
	CollisionInfo()                                                     // 0x006828F0
	{
		m_swipePosition = 0.0f;
		m_active = 0;
		m_swipeSpeed = 0.0f;
		m_boundSwipe = 1;
		m_swipeKind = SwipeTouch_None;
		m_controller = 0;
		m_collision = 0;
		for (int p = 0; p < 4; ++p)
		{
			m_params[p] = 0;
		}
	}

	unsigned int m_active;
	unsigned int m_boundSwipe;
	SwipeTouch m_swipeKind;
	float m_swipePosition;
	float m_swipeSpeed;
	unsigned int m_controller;
	unsigned int m_collision;
	unsigned int m_callback;
	const unsigned int* m_params[4];
};

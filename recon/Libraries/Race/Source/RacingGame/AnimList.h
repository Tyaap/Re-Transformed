#pragma once
// Hand-written. One animation list of the debug animation viewer (GameState_Viewer): the
// animations, as pointers into the animation database's stream infos (AnimStateInfo.h).
#include "Libraries/Race/Source/AnimStateInfo.h"

struct AnimList
{
	AnimList() : m_count(0), m_entries(0) {}

	int m_count;
	AnimationControllerStreamInfo** m_entries;
};

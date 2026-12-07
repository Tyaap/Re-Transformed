#pragma once
// CameoFidgetRecord: an animation record of CameoBehaviourStaticFidget (hand-written; the names are
// descriptive). A record is 12 bytes: the stream index of the way in, the animation and the way
// out (-1 for none). The cameo holds two std::vectors of them (idles and fidgets).
// Not verified against the running game.
#include "SlMemory/Common/SlMemory.h"
#include <vector>

class CameoFidgetRecord
{
public:
	int m_into;         // +0x0
	int m_animation;    // +0x4
	int m_outof;        // +0x8
};

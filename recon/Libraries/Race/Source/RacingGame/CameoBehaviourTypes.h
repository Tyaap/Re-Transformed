#pragma once
// Hand-written. The time line records a cameo behaviour keeps (CameoBehaviourBase, a std::vector):
// BuildTimeLines makes one for every time line node below the cameo object, with the node's tag hashed and
// the animation stream that is the node's parent, if any. Known: the size and the fields' use. Guessed: the
// names. Not verified against the running game.
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include <vector>
#include "SeCore/Common/SePtr.h"

class SeInstanceAnimationStreamNode;
class SeInstanceTimelineNode;

struct CameoTimeLine
{
	SePtr<SeInstanceTimelineNode> m_node;              // +0x00
	SePtr<SeInstanceAnimationStreamNode> m_animation;  // +0x08
	unsigned int m_hash;                                    // +0x10
};

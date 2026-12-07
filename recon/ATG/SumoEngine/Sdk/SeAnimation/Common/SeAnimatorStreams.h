#pragma once
// Hand-written. The streams an animator node updates this frame (SeInstanceAnimatorNode):
// an engine array (0x20 bytes from the game allocator) of 12-byte entries {stream node, time,
// weight}. Its flag word's bit 0x4000 marks storage the array does not own; the high half of that
// word is the step the array grows by (1 at first, then half its room again, at most 0xFFFF).
// Re-verdict pass 2026-11-24: the array is the engine's Se_TDataArray (same code, same layout).
// Known: the layout (AddNodeToUpdate, OnChildRemoveFromGraph, the deleting destructor). Assumed: the
// names. Not verified against the running game.
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/Se_TDataArray.h"

class SeInstanceNode;

struct SeAnimatorStream
{
	SeInstanceNode* m_pNode;      // +0x00 the stream node
	float m_time;                   // +0x04 where the stream's animation is evaluated
	float m_weight;                 // +0x08 (1: the blend starts over from this stream)
};

// the engine's object array (Se_TDataArray: its Add, the grow and the conditional storage store are
// part of AddNodeToUpdate; the deleting destructor is its Clear) and two words past it, 0x20 bytes in
// all.
class SeAnimatorStreamArray : public Se_TDataArray<SeAnimatorStream>
{
public:
	unsigned int m_unknown18[2];
};

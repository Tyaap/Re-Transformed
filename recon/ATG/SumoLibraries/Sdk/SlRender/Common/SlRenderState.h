#pragma once
#include "SlRenderStateTypes.h"

class SlRenderState
{
public:
	SlRenderState()
	{
		m_masks[0] = 0;
		m_masks[1] = 0;
		m_masks[2] = 0;
		m_masks[3] = 0;
	}  // no state change marked (0x00636320)
	// Guessed: the setter names, after the field each sets in both value sets
	void SetDepthWriteEnable(int value, int second);  // 0x00448EF0
	void SetCullCounterClockwise(int value, int second);  // 0x00524CF0
	void SetCullEnable(int value, int second);  // 0x00448EC0
	void SetColourWriteMask(int value, int second);  // 0x00454760
	void SetSrcBlend(int value, int second);  // 0x00458010
	void SetDestBlend(int value, int second);  // 0x00457FE0
	void Set(const SlRenderState& other);  // 0x00447A50

	union
	{
		unsigned int m_values[4];
		SlRenderStateBlendBits m_blend;
		SlRenderStateBits m_bits;
	}; // +0x0
	unsigned int m_masks[4]; // +0x10
	union { unsigned int m_values2[4]; SlRenderStateBits m_bits2; }; // +0x20
};

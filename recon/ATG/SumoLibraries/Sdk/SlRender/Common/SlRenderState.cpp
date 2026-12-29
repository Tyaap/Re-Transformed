#include "SlMemory/Common/SlMemory.h"
#include "SlRenderState.h"
#include "SlRenderStateManager.h"
#include "SlRender/PcDx9/SlRenderStateManager_Platform.h"
#include "SlRender/PcDx9/SlRenderContext.h"

namespace
{
	const unsigned int kStack_MaxDepth = 31;
}

void SlRenderStateManager::PushState(SlRenderContext& context, SlRenderState& state, unsigned int apply)
{
	if (context.m_stateDepth < kStack_MaxDepth)
	{
		const unsigned int depth = ++context.m_stateDepth;
		const unsigned int* const topValues = context.m_stateStack[depth - 1].m_block.m_values;
		unsigned int* const nextValues = context.m_stateStack[depth].m_block.m_values;

		const unsigned int* values = state.m_values;
		const unsigned int* masks = state.m_masks;
		const unsigned int* masks2 = state.m_values2;

		for (int i = 0; i < 4; ++i)
		{
			// the bits of the old top that stay: everything the new state does not mean, or
			// what its second set does not mean but the old top did
			const unsigned int keep = (~masks2[i] & context.m_stateStack[depth - 1].m_masks[i]) | ~masks[i];
			nextValues[i] = (values[i] & ~keep) | (topValues[i] & keep);
			context.m_stateStack[depth].m_masks[i] = (masks[i] & masks2[i]) | context.m_stateStack[depth - 1].m_masks[i];
		}
	}

	if (apply != 0)
	{
		SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 0);
	}
}

void SlRenderStateManager::PopState(SlRenderContext& context, unsigned int apply)
{
	if (context.m_stateDepth != 0)
	{
		--context.m_stateDepth;
	}

	if (apply != 0)
	{
		SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 0);
	}
}

// bit 27 of the first word, in the two value sets; the mask marks it as set
void SlRenderState::SetDepthWriteEnable(int value, int second)
{
	m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	m_values[0] ^= (static_cast<unsigned int>(value) << 0x1B ^ m_values[0]) & SlRenderStateMask0_DepthWriteEnable;
	m_values2[0] ^= (static_cast<unsigned int>(second) << 0x1B ^ m_values2[0]) & SlRenderStateMask0_DepthWriteEnable;
}

// bit 29 of the first word, likewise
void SlRenderState::SetCullEnable(int value, int second)
{
	m_masks[0] |= SlRenderStateMask0_CullEnable;
	m_values[0] ^= (static_cast<unsigned int>(value) << 0x1D ^ m_values[0]) & SlRenderStateMask0_CullEnable;
	m_values2[0] ^= (static_cast<unsigned int>(second) << 0x1D ^ m_values2[0]) & SlRenderStateMask0_CullEnable;
}

// bits 14-17 of the second word, likewise
void SlRenderState::SetColourWriteMask(int value, int second)
{
	m_masks[1] |= SlRenderStateMask1_ColourWriteMask;
	m_values[1] ^= (static_cast<unsigned int>(value) << 0xE ^ m_values[1]) & SlRenderStateMask1_ColourWriteMask;
	m_values2[1] ^= (static_cast<unsigned int>(second) << 0xE ^ m_values2[1]) & SlRenderStateMask1_ColourWriteMask;
}

// bits 4-7 of the first word, likewise
void SlRenderState::SetSrcBlend(int value, int second)
{
	m_masks[0] |= SlRenderStateMask0_SrcBlend;
	m_values[0] ^= (static_cast<unsigned int>(value) << 4 ^ m_values[0]) & SlRenderStateMask0_SrcBlend;
	m_values2[0] ^= (static_cast<unsigned int>(second) << 4 ^ m_values2[0]) & SlRenderStateMask0_SrcBlend;
}

// bits 8-11 of the first word, likewise
void SlRenderState::SetDestBlend(int value, int second)
{
	m_masks[0] |= SlRenderStateMask0_DestBlend;
	m_values[0] ^= (static_cast<unsigned int>(value) << 8 ^ m_values[0]) & SlRenderStateMask0_DestBlend;
	m_values2[0] ^= (static_cast<unsigned int>(second) << 8 ^ m_values2[0]) & SlRenderStateMask0_DestBlend;
}

// Merges another state into this one: its meant bits replace this one's, and all its masks are added.
void SlRenderState::Set(const SlRenderState& other)
{
	unsigned int* values = m_values;
	unsigned int* masks = m_masks;
	unsigned int* values2 = m_values2;
	const unsigned int* otherValues = other.m_values;
	const unsigned int* otherMasks = other.m_masks;
	const unsigned int* otherValues2 = other.m_values2;

	for (int i = 0; i < 4; ++i)
	{
		values[i] &= ~otherMasks[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		values[i] |= otherValues[i] & otherMasks[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		values2[i] &= ~otherMasks[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		values2[i] |= otherValues2[i] & otherMasks[i];
	}
	for (int i = 0; i < 4; ++i)
	{
		masks[i] |= otherMasks[i];
	}
}

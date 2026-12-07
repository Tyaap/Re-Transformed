// A render state block is four packed words (the values) and, for a change, a mask of the same
// shape. The frequency functions take the context, the block with the wanted values and the
// mask of what changed; for every bit group that changed and whose decoded value differs from the
// value cached in the context they store the new value and call IDirect3DDevice9::SetRenderState
// with the D3D render state (the context caches each state's last value). SetState works out the
// mask against the values last applied (four globals), or applies everything when its last argument
// is non-zero.
// Identifiers that are not from the matched symbols are
// descriptive guesses: g_RenderStateTable* (the three lookup tables of D3D enum values: 16 entries, 8 and 4), g_AppliedState (four words), Apply and Bits.
#include "SlRender/PcDx9/SlRenderState_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRenderStateManager_Platform.h"
#include "SlRenderContext.h"
#include <d3d9.h>
#include <windows.h>
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderer.h"

// lookup tables of D3D enum values for the packed fields
unsigned int g_RenderStateTableA[16] = {
	1u, 2u, 3u, 4u, 5u, 6u, 9u, 0xAu,
	7u, 8u, 1u, 1u, 2u, 3u, 1u, 0u
};    // 0x00BC12D8
// the blend operation field (3 bits) -> D3DBLENDOP; only 0..4 are used (5..7: no entry, 0)
unsigned int g_RenderStateTableB[8] = { D3DBLENDOP_ADD, D3DBLENDOP_SUBTRACT, D3DBLENDOP_MIN, D3DBLENDOP_MAX, D3DBLENDOP_REVSUBTRACT, 0u, 0u, 0u };     // 0x00BC0C1C
unsigned int g_RenderStateTableC[4] = { 1, 1, 2, 3 };                   // 0x00BC1300

namespace
{
	// kept: the same cached set is in line in SlRenderer_Platform, SlModel and SlDisplay_Platform (a shared inline).
	// The value is cached in the context (its last value for each D3D render state) and set on the
	// device (IDirect3DDevice9::SetRenderState) only when it is different
	inline void Apply(SlRenderContext& context, D3DRENDERSTATETYPE state, unsigned int value)
	{
		if (context.m_renderStates[state] != value)
		{
			context.m_renderStates[state] = value;
			context.m_pDevice->SetRenderState(state, value);
		}
	}
}

void SlRenderStateManager_Platform::SetState(SlRenderContext& context, SlRenderStateBlock& block, unsigned int applyAll)
{
	SlRenderStateBlock changed;
	const unsigned int* const wanted = block.m_values;

	bool high = true;
	if (applyAll == 0)
	{
		changed.m_values[0] = wanted[0] ^ g_AppliedState[0];
		changed.m_values[1] = wanted[1] ^ g_AppliedState[1];
		changed.m_values[2] = wanted[2] ^ g_AppliedState[2];
		changed.m_values[3] = wanted[3] ^ g_AppliedState[3];
		high = changed.m_values[0] != 0;
	}
	else
	{
		changed.m_values[0] = 0xFFFFFFFF;
		changed.m_values[1] = 0xFFFFFFFF;
		changed.m_values[2] = 0xFFFFFFFF;
		changed.m_values[3] = 0xFFFFFFFF;
	}

	if (high)
	{
		SetHighFrequencyStateBlock(context, block, changed);
		g_AppliedState[0] = wanted[0];
	}
	if (changed.m_values[1] != 0)
	{
		SetMidFrequencyStateBlock(context, block, changed);
		g_AppliedState[1] = wanted[1];
	}
	if (changed.m_values[3] != 0 || changed.m_values[2] != 0)
	{
		SetLowFrequencyStateBlock(context, block, changed);
		g_AppliedState[2] = wanted[2];
		g_AppliedState[3] = wanted[3];
	}
}

void SlRenderStateManager_Platform::SetHighFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock)
{
	if ((changedBlock.m_values[0] & 1) != 0)
	{
		Apply(context, D3DRS_ALPHABLENDENABLE, block.m_values[0] & 1);
	}
	if ((changedBlock.m_values[0] & 0xF0) != 0)
	{
		Apply(context, D3DRS_SRCBLEND, g_RenderStateTableA[block.m_values[0] >> 4 & 0xF]);
	}
	if ((changedBlock.m_values[0] & 0xF00) != 0)
	{
		Apply(context, D3DRS_DESTBLEND, g_RenderStateTableA[block.m_values[0] >> 8 & 0xF]);
	}
	if ((changedBlock.m_values[0] & 0x7000) != 0)
	{
		Apply(context, D3DRS_BLENDOP, g_RenderStateTableB[block.m_values[0] >> 12 & 7]);
	}
	if ((changedBlock.m_values[0] & 0x78000) != 0)
	{
		Apply(context, D3DRS_SRCBLENDALPHA, g_RenderStateTableA[block.m_values[0] >> 15 & 0xF]);
	}
	if ((changedBlock.m_values[0] & 0x780000) != 0)
	{
		Apply(context, D3DRS_DESTBLENDALPHA, g_RenderStateTableA[block.m_values[0] >> 19 & 0xF]);
	}
	if ((changedBlock.m_values[0] & 0x3800000) != 0)
	{
		Apply(context, D3DRS_BLENDOPALPHA, g_RenderStateTableB[block.m_values[0] >> 23 & 7]);
	}
	if ((changedBlock.m_values[0] & 0x4000000) != 0)
	{
		Apply(context, D3DRS_ZENABLE, block.m_values[0] >> 26 & 1);
	}
	if ((changedBlock.m_values[0] & 0x8000000) != 0)
	{
		Apply(context, D3DRS_ZWRITEENABLE, block.m_values[0] >> 27 & 1);
	}
	if ((((changedBlock.m_values[0] >> 1) | changedBlock.m_values[0]) & 0x10000000) != 0)
	{
		Apply(context, D3DRS_CULLMODE, g_RenderStateTableC[((block.m_values[0] >> 29 & 1) * 2) | block.m_values[0] >> 28 & 1]);
	}
	if ((changedBlock.m_values[0] & 0x40000000) != 0)
	{
		Apply(context, D3DRS_ALPHATESTENABLE, block.m_values[0] >> 30 & 1);
	}
	if (static_cast<unsigned char>(changedBlock.m_values[1]) != 0)
	{
		Apply(context, D3DRS_ALPHAREF, static_cast<unsigned int>(static_cast<unsigned char>(block.m_values[1])));
	}
}

void SlRenderStateManager_Platform::SetMidFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock)
{
	if ((changedBlock.m_values[1] & 0x3C000) != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE, block.m_values[1] >> 14 & 0xF);
	}
	if ((changedBlock.m_values[1] & 0x3C0000) != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE1, block.m_values[1] >> 18 & 0xF);
	}
	if ((changedBlock.m_values[1] & 0x3C00000) != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE2, block.m_values[1] >> 22 & 0xF);
	}
	if ((changedBlock.m_values[1] & 0x3C000000) != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE3, block.m_values[1] >> 26 & 0xF);
	}
	if ((changedBlock.m_values[1] & 0x700) != 0)
	{
		Apply(context, D3DRS_ALPHAFUNC, (block.m_values[1] >> 8 & 7) + 1);
	}
	if ((changedBlock.m_values[1] & 0x3800) != 0)
	{
		Apply(context, D3DRS_ZFUNC, (block.m_values[1] >> 11 & 7) + 1);
	}
	if ((changedBlock.m_values[1] & 0xC0000000) != 0)
	{
		Apply(context, D3DRS_FILLMODE, (block.m_values[1] >> 30) + 1);
	}
}

void SlRenderStateManager_Platform::SetLowFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock)
{
	if ((changedBlock.m_values[2] & 1) != 0)
	{
		Apply(context, D3DRS_STENCILENABLE, block.m_values[2] & 1);
	}
	if ((changedBlock.m_values[2] & 0x1FE) != 0)
	{
		Apply(context, D3DRS_STENCILMASK, block.m_values[2] >> 1 & 0xFF);
	}
	if ((changedBlock.m_values[2] & 0x1FE00) != 0)
	{
		Apply(context, D3DRS_STENCILREF, block.m_values[2] >> 9 & 0xFF);
	}
	if ((changedBlock.m_values[2] & 0x1FE0000) != 0)
	{
		Apply(context, D3DRS_STENCILWRITEMASK, block.m_values[2] >> 17 & 0xFF);
	}
	if ((changedBlock.m_values[2] & 0xE000000) != 0)
	{
		Apply(context, D3DRS_STENCILFUNC, (block.m_values[2] >> 25 & 7) + 1);
	}
	if ((changedBlock.m_values[2] & 0x70000000) != 0)
	{
		Apply(context, D3DRS_STENCILFAIL, (block.m_values[2] >> 28 & 7) + 1);
	}
	if ((changedBlock.m_values[3] & 7) != 0)
	{
		Apply(context, D3DRS_STENCILZFAIL, (block.m_values[3] & 7) + 1);
	}
	if ((changedBlock.m_values[3] & 0x38) != 0)
	{
		Apply(context, D3DRS_STENCILPASS, (block.m_values[3] >> 3 & 7) + 1);
	}
}

// One render state set on the device when it differs from the value the context last set.
int __fastcall SlRenderContext_SetRenderState(unsigned int value, unsigned int state, SlRenderContext& context)
{
	if (context.m_renderStates[state] != value)
	{
		context.m_renderStates[state] = value;
		return context.m_pDevice->SetRenderState(static_cast<D3DRENDERSTATETYPE>(state), value);
	}
	return 0;
}

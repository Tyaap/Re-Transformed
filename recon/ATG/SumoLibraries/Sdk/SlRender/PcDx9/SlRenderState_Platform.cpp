// A render state block is four packed words (the values) and, for a change, a mask of the same shape. The frequency
// functions take the context, the block with the wanted values and the mask of what changed; for every bit group that
// changed and whose decoded value differs from the value cached in the context they store the new value and call
// IDirect3DDevice9::SetRenderState with the D3D render state (the context caches each state's last value). SetState
// works out the mask against the values last applied (four globals), or applies everything when its last argument is
// non-zero.
#include "SlRenderState_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRenderStateManager_Platform.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlRenderer.h"
#include <d3d9.h>
#include <windows.h>

namespace
{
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

// the blend factor fields (SlBlendFactor) -> D3DBLEND
unsigned int g_RenderStateTableA[10] = { D3DBLEND_ZERO, D3DBLEND_ONE, D3DBLEND_SRCCOLOR, D3DBLEND_INVSRCCOLOR, D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA,
	D3DBLEND_DESTCOLOR, D3DBLEND_INVDESTCOLOR, D3DBLEND_DESTALPHA, D3DBLEND_INVDESTALPHA };  // 0x00BC12D8
// the blend operation field (3 bits) -> D3DBLENDOP
unsigned int g_RenderStateTableB[5] = { D3DBLENDOP_ADD, D3DBLENDOP_SUBTRACT, D3DBLENDOP_MIN, D3DBLENDOP_MAX, D3DBLENDOP_REVSUBTRACT };  // 0x00BC0C1C
// the cull enable and counter-clockwise bits -> D3DCULL
unsigned int g_RenderStateTableC[4] = { D3DCULL_NONE, D3DCULL_NONE, D3DCULL_CW, D3DCULL_CCW };  // 0x00BC1300

// not in the original: the states that a disabled switch makes moot (the blend factors and operations without
// blending, the alpha function and reference without the alpha test, the stencil function, operations, masks and
// reference without the stencil) are left as they are on the device. Materials leave them at differing values
// they do not use, so the push and pop around each draw changed them back and forth (some 15,000 calls a frame in
// a four player race), and each change dirtied the translation layer's pipeline state. A field left alone is
// held in g_DeferredState and looked at again (against the context's copy of the device's state) at every later
// SetState, so it is set as soon as its switch is turned on.
namespace
{
	unsigned int g_DeferredState[4];
}

void SlRenderStateManager_Platform::SetState(SlRenderContext& context, SlRenderStateBlock& block, unsigned int applyAll)
{
	SlRenderStateBlock changed;
	const unsigned int* const wanted = block.m_values;

	unsigned int moot[4] = { 0, 0, 0, 0 };
	if (applyAll == 0)
	{
		changed.m_values[0] = (wanted[0] ^ g_AppliedState[0]) | g_DeferredState[0];
		changed.m_values[1] = (wanted[1] ^ g_AppliedState[1]) | g_DeferredState[1];
		changed.m_values[2] = (wanted[2] ^ g_AppliedState[2]) | g_DeferredState[2];
		changed.m_values[3] = (wanted[3] ^ g_AppliedState[3]) | g_DeferredState[3];
		if ((wanted[0] & 1) == 0)
		{
			moot[0] |= 0x3FFFFF0;  // SRCBLEND to BLENDOPALPHA
		}
		if ((wanted[0] & 0x40000000) == 0)
		{
			moot[1] |= 0x7FF;  // ALPHAREF, ALPHAFUNC
		}
		if ((wanted[2] & 1) == 0)
		{
			moot[2] |= 0x7FFFFFFE;  // STENCILMASK to STENCILFAIL
			moot[3] |= 0x3F;  // STENCILZFAIL, STENCILPASS
		}
		for (int i = 0; i < 4; ++i)
		{
			g_DeferredState[i] = changed.m_values[i] & moot[i];
			changed.m_values[i] &= ~moot[i];
		}
	}
	else
	{
		changed.m_values[0] = 0xFFFFFFFF;
		changed.m_values[1] = 0xFFFFFFFF;
		changed.m_values[2] = 0xFFFFFFFF;
		changed.m_values[3] = 0xFFFFFFFF;
		for (int i = 0; i < 4; ++i)
		{
			g_DeferredState[i] = 0;
		}
	}
	// (ALPHAREF, in the second word, is set with the first word's block)
	const bool high = changed.m_values[0] != 0 || static_cast<unsigned char>(changed.m_values[1]) != 0;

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
	if ((changedBlock.m_bits.m_blendEnable & SlRenderStateBlendEnable_Target0) != 0)
	{
		Apply(context, D3DRS_ALPHABLENDENABLE, block.m_bits.m_blendEnable & SlRenderStateBlendEnable_Target0);
	}
	if (changedBlock.m_bits.m_srcBlend != 0)
	{
		Apply(context, D3DRS_SRCBLEND, g_RenderStateTableA[block.m_bits.m_srcBlend]);
	}
	if (changedBlock.m_bits.m_destBlend != 0)
	{
		Apply(context, D3DRS_DESTBLEND, g_RenderStateTableA[block.m_bits.m_destBlend]);
	}
	if (changedBlock.m_bits.m_blendOp != 0)
	{
		Apply(context, D3DRS_BLENDOP, g_RenderStateTableB[block.m_bits.m_blendOp]);
	}
	if (changedBlock.m_bits.m_srcBlendAlpha != 0)
	{
		Apply(context, D3DRS_SRCBLENDALPHA, g_RenderStateTableA[block.m_bits.m_srcBlendAlpha]);
	}
	if (changedBlock.m_bits.m_destBlendAlpha != 0)
	{
		Apply(context, D3DRS_DESTBLENDALPHA, g_RenderStateTableA[block.m_bits.m_destBlendAlpha]);
	}
	if (changedBlock.m_bits.m_blendOpAlpha != 0)
	{
		Apply(context, D3DRS_BLENDOPALPHA, g_RenderStateTableB[block.m_bits.m_blendOpAlpha]);
	}
	if (changedBlock.m_bits.m_depthEnable != 0)
	{
		Apply(context, D3DRS_ZENABLE, block.m_bits.m_depthEnable);
	}
	if (changedBlock.m_bits.m_depthWriteEnable != 0)
	{
		Apply(context, D3DRS_ZWRITEENABLE, block.m_bits.m_depthWriteEnable);
	}
	if ((changedBlock.m_bits.m_cullEnable | changedBlock.m_bits.m_cullCounterClockwise) != 0)
	{
		Apply(context, D3DRS_CULLMODE, g_RenderStateTableC[(block.m_bits.m_cullEnable * 2) | block.m_bits.m_cullCounterClockwise]);
	}
	if (changedBlock.m_bits.m_alphaTestEnable != 0)
	{
		Apply(context, D3DRS_ALPHATESTENABLE, block.m_bits.m_alphaTestEnable);
	}
	if (changedBlock.m_bits.m_alphaRef != 0)
	{
		Apply(context, D3DRS_ALPHAREF, block.m_bits.m_alphaRef);
	}
}

void SlRenderStateManager_Platform::SetMidFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock)
{
	if (changedBlock.m_bits.m_colourWriteMask != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE, block.m_bits.m_colourWriteMask);
	}
	if (changedBlock.m_bits.m_colourWriteMask1 != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE1, block.m_bits.m_colourWriteMask1);
	}
	if (changedBlock.m_bits.m_colourWriteMask2 != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE2, block.m_bits.m_colourWriteMask2);
	}
	if (changedBlock.m_bits.m_colourWriteMask3 != 0)
	{
		Apply(context, D3DRS_COLORWRITEENABLE3, block.m_bits.m_colourWriteMask3);
	}
	if (changedBlock.m_bits.m_alphaFunc != 0)
	{
		Apply(context, D3DRS_ALPHAFUNC, block.m_bits.m_alphaFunc + 1);
	}
	if (changedBlock.m_bits.m_depthFunc != 0)
	{
		Apply(context, D3DRS_ZFUNC, block.m_bits.m_depthFunc + 1);
	}
	if (changedBlock.m_bits.m_fillMode != 0)
	{
		Apply(context, D3DRS_FILLMODE, block.m_bits.m_fillMode + 1);
	}
}

void SlRenderStateManager_Platform::SetLowFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock)
{
	if (changedBlock.m_bits.m_stencilEnable != 0)
	{
		Apply(context, D3DRS_STENCILENABLE, block.m_bits.m_stencilEnable);
	}
	if (changedBlock.m_bits.m_stencilMask != 0)
	{
		Apply(context, D3DRS_STENCILMASK, block.m_bits.m_stencilMask);
	}
	if (changedBlock.m_bits.m_stencilRef != 0)
	{
		Apply(context, D3DRS_STENCILREF, block.m_bits.m_stencilRef);
	}
	if (changedBlock.m_bits.m_stencilWriteMask != 0)
	{
		Apply(context, D3DRS_STENCILWRITEMASK, block.m_bits.m_stencilWriteMask);
	}
	if (changedBlock.m_bits.m_stencilFunc != 0)
	{
		Apply(context, D3DRS_STENCILFUNC, block.m_bits.m_stencilFunc + 1);
	}
	if (changedBlock.m_bits.m_stencilFail != 0)
	{
		Apply(context, D3DRS_STENCILFAIL, block.m_bits.m_stencilFail + 1);
	}
	if (changedBlock.m_bits.m_stencilDepthFail != 0)
	{
		Apply(context, D3DRS_STENCILZFAIL, block.m_bits.m_stencilDepthFail + 1);
	}
	if (changedBlock.m_bits.m_stencilPass != 0)
	{
		Apply(context, D3DRS_STENCILPASS, block.m_bits.m_stencilPass + 1);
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

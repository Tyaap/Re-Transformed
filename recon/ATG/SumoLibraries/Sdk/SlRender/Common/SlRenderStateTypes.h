#pragma once
// The values of the render state fields (SlRenderStateManager_Platform::SetState): the compare functions, stencil
// operations and fill modes are the D3D values less one, the blend factors and operations go through
// g_RenderStateTableA / B. Factors 10-15 have no D3D9 meaning and are left out. Guessed: every name.

// ALPHAFUNC / ZFUNC / STENCILFUNC (D3DCMP - 1)
enum SlCompareFunc
{
	SlCompareFunc_Never = 0,
	SlCompareFunc_Less = 1,
	SlCompareFunc_Equal = 2,
	SlCompareFunc_LessEqual = 3,
	SlCompareFunc_Greater = 4,
	SlCompareFunc_NotEqual = 5,
	SlCompareFunc_GreaterEqual = 6,
	SlCompareFunc_Always = 7
};

// STENCILFAIL / STENCILZFAIL / STENCILPASS (D3DSTENCILOP - 1)
enum SlStencilOp
{
	SlStencilOp_Keep = 0,
	SlStencilOp_Zero = 1,
	SlStencilOp_Replace = 2,
	SlStencilOp_IncrSat = 3,
	SlStencilOp_DecrSat = 4,
	SlStencilOp_Invert = 5,
	SlStencilOp_Incr = 6,
	SlStencilOp_Decr = 7
};

// SRCBLEND / DESTBLEND (+ the alpha ones) through g_RenderStateTableA
enum SlBlendFactor
{
	SlBlendFactor_Zero = 0,
	SlBlendFactor_One = 1,
	SlBlendFactor_SrcColour = 2,
	SlBlendFactor_InvSrcColour = 3,
	SlBlendFactor_SrcAlpha = 4,
	SlBlendFactor_InvSrcAlpha = 5,
	SlBlendFactor_DestColour = 6,
	SlBlendFactor_InvDestColour = 7,
	SlBlendFactor_DestAlpha = 8,
	SlBlendFactor_InvDestAlpha = 9
};

// BLENDOP / BLENDOPALPHA through g_RenderStateTableB
enum SlBlendOp
{
	SlBlendOp_Add = 0,
	SlBlendOp_Subtract = 1,
	SlBlendOp_Min = 2,
	SlBlendOp_Max = 3,
	SlBlendOp_RevSubtract = 4
};

// FILLMODE (D3DFILLMODE - 1)
enum SlFillMode
{
	SlFillMode_Point = 0,
	SlFillMode_Wireframe = 1,
	SlFillMode_Solid = 2
};

// The first word of a render state block (SlRenderState's values, masks and second values) as
// the particle system's blend setup writes it (SeInstanceParticleSystemNode::SetRenderStateBlend): the colour
// blend in bits 0-14, the separate alpha blend in bits 15-25. The single-bit setters elsewhere (bits 4-7,
// bits 8-11, bits 27-29) touch the same word. Guessed: every name. The factor values written look like the
// SlBlendFactor values and the operation an SlBlendOp.
struct SlRenderStateBlendBits
{
	unsigned int m_blendEnable : 1;         // bit 0
	unsigned int m_blendBits1 : 3;          // bits 1-3 (cleared with the enable)
	unsigned int m_srcBlend : 4;            // bits 4-7
	unsigned int m_destBlend : 4;           // bits 8-11
	unsigned int m_blendOp : 3;             // bits 12-14
	unsigned int m_srcBlendAlpha : 4;       // bits 15-18
	unsigned int m_destBlendAlpha : 4;      // bits 19-22
	unsigned int m_blendOpAlpha : 3;        // bits 23-25
	unsigned int m_otherStates : 6;         // bits 26-31 (single-bit states)
};

// The bits of each field in the words of a render state block (SlRenderState::m_masks; the fields are SlRenderStateBits).
// Guessed: the names.
enum SlRenderStateMask0
{
	SlRenderStateMask0_BlendEnable = 0xF,
	SlRenderStateMask0_SrcBlend = 0xF0,
	SlRenderStateMask0_DestBlend = 0xF00,
	SlRenderStateMask0_BlendOp = 0x7000,
	SlRenderStateMask0_SrcBlendAlpha = 0x78000,
	SlRenderStateMask0_DestBlendAlpha = 0x780000,
	SlRenderStateMask0_BlendOpAlpha = 0x3800000,
	SlRenderStateMask0_DepthEnable = 0x4000000,
	SlRenderStateMask0_DepthWriteEnable = 0x8000000,
	SlRenderStateMask0_CullCounterClockwise = 0x10000000,
	SlRenderStateMask0_CullEnable = 0x20000000,
	SlRenderStateMask0_AlphaTestEnable = 0x40000000,
	SlRenderStateMask0_Blend = 0x7FFF,  // the colour blend
	SlRenderStateMask0_BlendSeparate = 0x3FFFFFF  // the colour and the alpha blend
};

enum SlRenderStateMask1
{
	SlRenderStateMask1_AlphaRef = 0xFF,
	SlRenderStateMask1_AlphaFunc = 0x700,
	SlRenderStateMask1_DepthFunc = 0x3800,
	SlRenderStateMask1_ColourWriteMask = 0x3C000,
	SlRenderStateMask1_ColourWriteMask1 = 0x3C0000,
	SlRenderStateMask1_ColourWriteMask2 = 0x3C00000,
	SlRenderStateMask1_ColourWriteMask3 = 0x3C000000,
	SlRenderStateMask1_FillMode = 0xC0000000,
	SlRenderStateMask1_ColourWriteMasks = 0x3FFFC000  // all four targets
};

enum SlRenderStateMask2
{
	SlRenderStateMask2_StencilEnable = 0x1,
	SlRenderStateMask2_StencilMask = 0x1FE,
	SlRenderStateMask2_StencilRef = 0x1FE00,
	SlRenderStateMask2_StencilWriteMask = 0x1FE0000,
	SlRenderStateMask2_StencilFunc = 0xE000000,
	SlRenderStateMask2_StencilFail = 0x70000000
};

enum SlRenderStateMask3
{
	SlRenderStateMask3_StencilDepthFail = 0x7,
	SlRenderStateMask3_StencilPass = 0x38
};

// The bits of m_blendEnable: probably one per render target like the four colour write masks; D3D9 has one enable for all and
// only the first is read. Guessed: the name.
enum SlRenderStateBlendEnable
{
	SlRenderStateBlendEnable_Target0 = 1
};

// The four words of a render state block with every state SlRenderStateManager_Platform
// applies from them:
// word 0 the blend, depth, cull and alpha test enables, word 1 the alpha reference and the
// compare functions (D3DCMP - 1), the colour write masks and the fill mode, words 2 and 3 the stencil states. The cull mode is
// D3DCULL_NONE unless m_cullEnable is set, then counter-clockwise when m_cullCounterClockwise is.
// Used by SiffRendererEmMaterialData::CreateMaterial, which fills a whole state.
//
// Guessed: every name (from the D3D9 state each field goes to). Not verified against the game.
struct SlRenderStateBits
{
	unsigned int m_blendEnable : 4;             // word 0 bits 0-3 ALPHABLENDENABLE
	unsigned int m_srcBlend : 4;                // bits 4-7 SRCBLEND (SlBlendFactor)
	unsigned int m_destBlend : 4;               // bits 8-11 DESTBLEND
	unsigned int m_blendOp : 3;                 // bits 12-14 BLENDOP
	unsigned int m_srcBlendAlpha : 4;           // bits 15-18 SRCBLENDALPHA
	unsigned int m_destBlendAlpha : 4;          // bits 19-22 DESTBLENDALPHA
	unsigned int m_blendOpAlpha : 3;            // bits 23-25 BLENDOPALPHA
	unsigned int m_depthEnable : 1;             // bit 26 ZENABLE
	unsigned int m_depthWriteEnable : 1;        // bit 27 ZWRITEENABLE
	unsigned int m_cullCounterClockwise : 1;    // bit 28 CULLMODE CW / CCW
	unsigned int m_cullEnable : 1;              // bit 29 CULLMODE not NONE
	unsigned int m_alphaTestEnable : 1;         // bit 30 ALPHATESTENABLE
	unsigned int m_unknownBit31 : 1;                   // bit 31
	unsigned int m_alphaRef : 8;                // word 1 bits 0-7 ALPHAREF
	unsigned int m_alphaFunc : 3;               // bits 8-10 ALPHAFUNC (D3DCMP - 1)
	unsigned int m_depthFunc : 3;               // bits 11-13 ZFUNC (D3DCMP - 1)
	unsigned int m_colourWriteMask : 4;         // bits 14-17 COLORWRITEENABLE
	unsigned int m_colourWriteMask1 : 4;        // bits 18-21 COLORWRITEENABLE1
	unsigned int m_colourWriteMask2 : 4;        // bits 22-25 COLORWRITEENABLE2
	unsigned int m_colourWriteMask3 : 4;        // bits 26-29 COLORWRITEENABLE3
	unsigned int m_fillMode : 2;                // bits 30-31 FILLMODE
	unsigned int m_stencilEnable : 1;           // word 2 bit 0 STENCILENABLE
	unsigned int m_stencilMask : 8;             // bits 1-8 STENCILMASK
	unsigned int m_stencilRef : 8;              // bits 9-16 STENCILREF
	unsigned int m_stencilWriteMask : 8;        // bits 17-24 STENCILWRITEMASK
	unsigned int m_stencilFunc : 3;             // bits 25-27 STENCILFUNC (D3DCMP - 1)
	unsigned int m_stencilFail : 3;             // bits 28-30 STENCILFAIL (D3DSTENCILOP - 1)
	unsigned int m_unknownBit95 : 1;              // bit 31
	unsigned int m_stencilDepthFail : 3;        // word 3 bits 0-2 STENCILZFAIL (D3DSTENCILOP - 1)
	unsigned int m_stencilPass : 3;             // bits 3-5 STENCILPASS (D3DSTENCILOP - 1)
	unsigned int m_word3Rest : 26;              // bits 6-31
};

// The four value words of a render state as the state manager applies them (an SlRenderState's values, one
// entry of the render context's state stack, or the words that changed since the last one applied): word 0
// the high frequency states, word 1 the middle ones, words 2 and 3 the low frequency ones
// (SlRenderStateManager_Platform::SetState).
class SlRenderStateBlock
{
public:
	union
	{
		unsigned int m_values[4];
		SlRenderStateBits m_bits;
	};
};

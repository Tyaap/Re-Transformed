#pragma once
// Hand-written. The setup the SumoTool renderer (SiffRendererEm, ST_EmRenderer.cpp) fills in for
// each of its 15 material slots on the render thread: the
// renderer's material node to fill, a base material by name hash, the vertex declaration to bind
// and the render state the instanced material gets. CreateMaterial packs the state
// fields into an SlRenderState and gives the node the instanced material.
// Known: the 0x40-byte layout and where CreateMaterial puts each field in the state words. The field
// meanings follow from the D3D9 render states SlRenderStateManager_Platform applies those bits to
// (ALPHABLENDENABLE, SRCBLEND, DESTBLEND, BLENDOP, ZENABLE, ZWRITEENABLE, ALPHATESTENABLE, ZFUNC
// and ALPHAFUNC as D3DCMP - 1, COLORWRITEENABLE); blend factors count from 0 (4 source alpha,
// 5 inverse source alpha).
// Guessed: the names of the type and its fields. Not verified against the running game.
#include "SeCore/Common/SePtr.h"

class SeDefinitionMaterialNode;
class SeNodeBase;
class SlRenderContext;
class SlVertexDeclaration;

class SiffRendererEmMaterialData
{
public:
	SePtr<SeDefinitionMaterialNode> m_node;        // +0x00 the renderer's material node to fill
	SePtr<SeNodeBase> m_reservedNode;                // +0x08 cleared, never set or read
	int m_srcBlend;                                     // +0x10 state word 0 bits 4-7
	int m_destBlend;                                    // +0x14 word 0 bits 8-11
	int m_blendOp;                                      // +0x18 word 0 bits 12-14
	int m_depthFunc;                                    // +0x1C word 1 bits 11-13
	int m_alphaFunc;                                    // +0x20 word 1 bits 8-10
	int m_alphaTestEnable;                              // +0x24 word 0 bit 30
	int m_blendEnable;                                  // +0x28 word 0 bits 0-3
	int m_depthEnable;                                  // +0x2C word 0 bit 26
	int m_depthWriteEnable;                             // +0x30 word 0 bit 27
	int m_colourWriteMask;                              // +0x34 word 1 bits 14-17
	unsigned int m_materialHash;                        // +0x38 the base SlMaterial2's name hash
	SlVertexDeclaration* m_pVertexDeclaration;        // +0x3C bound to the instanced material

	// 0x0049FC10: the base material instanced with these states and bound to the declaration,
	// then given to m_node
	void CreateMaterial(SlRenderContext& context) const;
};

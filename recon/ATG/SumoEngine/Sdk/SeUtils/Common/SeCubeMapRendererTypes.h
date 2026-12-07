#pragma once
// Hand-written. The flag word of the cube map renderer definitions (of SeDefinitionCubeMapRendererNode and
// SeDefinitionDynamicCubeMapRendererNode).
// Known from the PC binary: the attribute table edits the low byte as "CubeMapFormat" (an SlTexture format), bit 8
// "ContinuousUpdate", bit 9 "ForceWorldAligned", bits 10..11 "CycleType" (6x1, 3x2, 2x3, 1x6 renders) and bit 12
// "ForwardRender"; the render tasks read the same bits.
// Guessed: the type and member names.
struct SeCubeMapRendererFlags
{
	unsigned int m_format : 8;              // texture format (SlTextureCreationParams::m_format)
	unsigned int m_continuousUpdate : 1;    // bit 8: the faces start again after the last one
	unsigned int m_forceWorldAligned : 1;   // bit 9: faces look along the world axes
	unsigned int m_cycleType : 2;           // bits 10..11: faces per update 1, 2, 3 or 6
	unsigned int m_forwardRender : 1;       // bit 12
	unsigned int m_rest : 19;
};

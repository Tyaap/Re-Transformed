#pragma once
// The flag word of the cube map renderer definitions (of SeDefinitionCubeMapRendererNode and
// SeDefinitionDynamicCubeMapRendererNode). Guessed: the type and member names.
struct SeCubeMapRendererFlags
{
	unsigned int m_format : 8;              // texture format (SlTextureCreationParams::m_format)
	unsigned int m_continuousUpdate : 1;    // bit 8: the faces start again after the last one
	unsigned int m_forceWorldAligned : 1;   // bit 9: faces look along the world axes
	unsigned int m_cycleType : 2;           // bits 10..11: faces per update 1, 2, 3 or 6
	unsigned int m_forwardRender : 1;       // bit 12
	unsigned int m_rest : 19;
};

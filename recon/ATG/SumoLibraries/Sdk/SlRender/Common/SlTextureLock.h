#pragma once
// Hand-written (file name Guessed): what SlTexture_Platform::Lock fills for one face/slice and mip level
// of a texture (cleared first; the row pitch and the first texel), and Unlock takes
// back. Known from the PC lock code and its users (the PSSM rotation texture, the SSAO noise, the
// GI volume textures). The names are descriptive.
struct SlTextureLock
{
	unsigned int m_pitch;   // +0x0 bytes from one row to the next
	char* m_pBits;          // +0x4 the first texel
	// +0x8 .. +0x14: frame space the users reserve (0x18 lock); the PC Lock never writes it. Four words,
	// not an array (SeDefinitionTextureNode::OnCopyDataRuntimeTextureTask).
	unsigned int m_unknown8;
	unsigned int m_unknownC;
	unsigned int m_unknown10;
	unsigned int m_unknown14;
};

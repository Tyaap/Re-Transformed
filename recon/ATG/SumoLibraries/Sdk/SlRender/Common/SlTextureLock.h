#pragma once
// (file name Guessed): what SlTexture_Platform::Lock fills for one face/slice and mip level of a texture (cleared
// first; the row pitch and the first texel), and Unlock takes back. The names are descriptive.
struct SlTextureLock
{
	unsigned int m_pitch; // +0x0 bytes from one row to the next
	char* m_pBits; // +0x4 the first texel
	// four words of frame space the users reserve; the PC Lock never writes them. Not an array
	// (SeDefinitionTextureNode::OnCopyDataRuntimeTextureTask).
	unsigned int m_unknown8;
	unsigned int m_unknownC;
	unsigned int m_unknown10;
	unsigned int m_unknown14;
};

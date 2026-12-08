#pragma once
// The runtime primitives' limits, SlRuntimePrim::ms_Prefs (0x18 bytes): the vertex and index limits of the
// position-colour and position-colour-texture primitives, then the two buffer counts, one per buffer set of the
// manager. SePrimManager::OnCreateObjects overwrites all six from its own settings. Guessed: the type and member names.

struct SlRuntimePrimPrefs
{
	unsigned int m_maxPosColVertices; // +0x00
	unsigned int m_maxPosColIndices; // +0x04
	unsigned int m_maxPosColTexVertices; // +0x08
	unsigned int m_maxPosColTexIndices; // +0x0C
	unsigned int m_bufferCounts[2]; // +0x10
};

#pragma once
// Hand-written. The runtime primitives' limits, SlRuntimePrim::ms_Prefs (0x18 bytes; the original's static member of that
// name and size, filled with the same values: four 30000s and two 1s).
// Known: the four limits from SlRuntimePrim::GetPosColBuffer / GetPosColTexBuffer, which refuse a request past them with
// "Cannot satisfy request for %d Vertices" / "... Indices" and print the limit; the two counts, which passes each to set up
// one of the manager's two buffer sets (8 bytes each).
// SePrimManager::OnCreateObjects overwrites all six from its own settings.
// Assumed: the type and member names. Not verified against the running game.

struct SlRuntimePrimPrefs
{
	unsigned int m_maxPosColVertices;                   // +0x00
	unsigned int m_maxPosColIndices;                    // +0x04
	unsigned int m_maxPosColTexVertices;                // +0x08
	unsigned int m_maxPosColTexIndices;                 // +0x0C
	unsigned int m_bufferCounts[2];                     // +0x10
};

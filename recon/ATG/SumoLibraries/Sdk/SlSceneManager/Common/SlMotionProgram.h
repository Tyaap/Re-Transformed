#pragma once
// Not in the original game: a vertex program that draws motion, made from one of the game's own.
#include <vector>

struct SlMotionProgram
{
	// where the previous frame's constants go: those of the world and the view (c128 to c145) moved up by this much
	enum { kFirstMoved = 128, kLastMoved = 145, kMovedBy = 94 };

	std::vector<unsigned long> m_code;  // vs_3_0: o0 the position, TEXCOORD0 the same, TEXCOORD1 the previous frame's
	bool m_animated;                    // the position follows the time or the camera, not only the world matrix
	const char* m_pError;               // why there is none (0: made)

	// previousPosition: the previous frame's vertices are an input of their own (POSITION1), as skinned meshes need
	bool Build(const unsigned long* code, bool previousPosition);
};

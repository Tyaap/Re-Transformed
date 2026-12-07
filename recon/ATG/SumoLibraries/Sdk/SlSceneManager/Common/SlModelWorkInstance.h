#pragma once
// Hand-written. One instance of a model as the render commands run over it (SlModel::DrawInstances
// 0x00424620): the scene tasks fill runs of them (matrix, pass mask, level of detail selector, view
// state) for SlModel_Platform::RenderInstances; the commands add the part's matrix and frustum. The
// original reads it with aligned SSE moves, so it is 16-aligned.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

// Where a model part lies against the view frustum (SlModel_ClassifySphere; 0 before the test).
// Guessed: the names. Known: the values.
enum SlModelVisibility
{
	SlModelVisibility_Unknown = 0,
	SlModelVisibility_Outside = 1,
	SlModelVisibility_Crossing = 2,
	SlModelVisibility_Inside = 3
};

struct SlModelWorkInstance;

struct __declspec(align(16)) SlModelWorkInstance
{
	SlSimdMath::SlMatrix4 m_matrix;       // +0x00 used for a part with no bone
	SlSimdMath::SlMatrix4 m_poseBase;     // +0x40 what the bones are relative to
	unsigned int m_mask;                    // +0x80
	union
	{
		unsigned char m_selectors[4];       // +0x84 the values the commands select on
		unsigned int m_selectorWord;        // +0x84 all four (SlModel::Render)
	};
	unsigned short m_cull;                  // +0x88 the whole instance: 1 out, 2 in part, 3 in
	unsigned short m_visibility;            // +0x8A the part: 0 not yet known, 1 out, 2 in part, 3 in
	SlSimdMath::SlMatrix4 m_nodeMatrix;   // +0x90 the part's matrix
	SlSimdMath::SlMatrix4 m_planes;       // +0xD0 the part's frustum, when it is in part
};

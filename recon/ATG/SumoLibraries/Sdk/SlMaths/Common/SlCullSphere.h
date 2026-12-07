#pragma once
// Hand-written: the scene manager's cull sphere (SlCullSphere in the original's signatures of
// SlSceneSphereTreeFactory::AddSphere and the sphere tree callbacks). A scene entity keeps its
// world sphere as one (centre and radius, written from its matrix and local
// sphere) and the sphere tree's copy it was given.
// Known: the centre/radius layout of the entity's copy. Guessed: that the tree's spheres start
// the same way (only pointers to them are handled here). Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlCullSphere
{
public:
	static int Contains(const SlCullSphere& inner, const SlCullSphere& outer);  // 0x0041CBE0
	void Set(const SlAABB_CE& box);  // 0x0041CA10
	void Set(const SlAABB_MinMax& box);  // 0x0041CA60
	void Merge(const SlCullSphere& other);  // 0x0041CAC0

	SlSimdMath::SlVector4 m_sphere;       // +0x00 centre (x, y, z) and radius (w)
};

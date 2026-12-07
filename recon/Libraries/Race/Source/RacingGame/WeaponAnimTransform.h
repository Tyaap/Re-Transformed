// Shared by WeaponAnim_Flippy.cpp and WeaponAnim_IceCannon.cpp: the weapon's size as each
// file reads it (the matrix, node and trail updates are written out in each file).
#pragma once
#include "GameEffectParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "WeaponObject.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"

// the weapon's size through a by-value getter: each use loads it on the x87 stack and
// stores it for the SIMD float (fld / fstp / movss).
inline float WeaponAnimSize(const WeaponObject* weapon)
{
	return weapon->m_modelScale;
}

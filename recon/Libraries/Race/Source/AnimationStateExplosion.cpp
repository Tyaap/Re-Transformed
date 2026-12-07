// Picks the animation for the explosion reaction from five bits of the owner's flag word: bit 2, 3, 0, 1 and 4, in that
// order of priority, each with its own animation hash (five globals). The choice is dropped (-1) while the vehicle
// transform service reports that its current transform is not this state, or when the animation does not have the stream
// (the animator state's virtual function says so).
// g_ExplosionAnim_* are descriptive (the five globals are not constants in the file: the values are written at load).
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is
// given here, as in AnimationStateSquash.cpp.
#include "AnimationStateExplosion.h"
#include "AnimationStateSelector.h"
#include "Animator.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

inline GenHashTable_AnimationHashes AnimationHash(unsigned int value)
{
	const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(value);
	return hash;
}
unsigned int g_ExplosionAnim_04 = HASH_Anim_Explosion_Right;                         // 0x00BAAD04  bit 0
unsigned int g_ExplosionAnim_08 = HASH_Anim_Explosion_Left;                         // 0x00BAAD08  bit 1
unsigned int g_ExplosionAnim_0C = HASH_Anim_Shunt_Front_Medium;                         // 0x00BAAD0C  bit 2
unsigned int g_ExplosionAnim_10 = HASH_Anim_Shunt_Back_Medium;                         // 0x00BAAD10  bit 3
unsigned int g_ExplosionAnim_14 = HASH_Anim_Flipout;     // 0x00BAAD14  bit 4

namespace
{
	const unsigned int kNone = 0xFFFFFFFF;
}

AnimationStateExplosion::AnimationStateExplosion(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateExplosion::SelectAnimToPlay()
{
	unsigned int result = kNone;

	if (m_pParams == 0)
	{
		return static_cast<int>(result);
	}

	const unsigned int flags = (m_pParams->m_request.m_all >> 4) & 0x1F;
	if ((flags & 4) != 0)
	{
		result = g_ExplosionAnim_0C;
	}
	else if ((flags & 8) != 0)
	{
		result = g_ExplosionAnim_10;
	}
	else if ((flags & 1) != 0)
	{
		result = g_ExplosionAnim_04;
	}
	else if ((flags & 2) != 0)
	{
		result = g_ExplosionAnim_08;
	}
	else if ((flags & 0x10) != 0)
	{
		result = g_ExplosionAnim_14;
	}
	else
	{
		result = kNone;
	}

	Animator* const owner = m_pAnimator;
	if (owner == 0)
	{
		return static_cast<int>(result);
	}

	Animator* const animator = owner->m_pVehicleAnimator;
	if (animator != 0)
	{
		::AnimationStateSelector* const animatorState =
			static_cast<::AnimationStateSelector*>(animator->GetAnimationState(AnimationHash(m_hash)));

		if (animatorState != 0 &&
			(animator->m_stateIndex <= 0 ||
				(animator->GetTopQueuedStateHash() == m_hash &&
					animator->m_entering == 1)))
		{
			if (animatorState->GetStreamIndex(static_cast<int>(result)) >= 0)
			{
				return static_cast<int>(result);
			}
		}
		return static_cast<int>(kNone);
	}
	return static_cast<int>(result);
}
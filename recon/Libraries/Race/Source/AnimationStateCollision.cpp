// The collision bits and the two-bit variant are read from the request word of the animation parameters.
#include "AnimationControllerStream.h"
#include "AnimationStateCollision.h"
#include "Animator.h"
#include "RacerAnimParams.h"
#include "GenHashTable_AnimationHashes.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const int kNoAnim = -1;

	// Guessed: the names.
	enum
	{
		kCollisionFlag_Left = 1,
		kCollisionFlag_Right = 2,
		kCollisionFlag_Front = 4,
		kCollisionFlag_Back = 8,
		kCollisionFlag_Any = 0xF
	};

	const unsigned int kCollisionVariantShift = 9;      // two bits of the same request word
	const unsigned int kCollisionVariantMask = 3;
}

// Four rows (one per variant) of four animation name hashes (one per collision flag bit, in bit order).
unsigned int g_collisionAnimTable[4][4] = {
	{ HASH_Anim_Shunt_Left_Soft, HASH_Anim_Shunt_Right_Soft, HASH_Anim_Shunt_Front_Soft, HASH_Anim_Shunt_Back_Soft },
	{ HASH_Anim_Shunt_Left_Medium, HASH_Anim_Shunt_Right_Medium, HASH_Anim_Shunt_Front_Medium, HASH_Anim_Shunt_Back_Medium },
	{ HASH_Anim_Shunt_Left_Hard, HASH_Anim_Shunt_Right_Hard, HASH_Anim_Shunt_Front_Hard, HASH_Anim_Shunt_Back_Hard },
	{ HASH_Anim_Spinout_Left, HASH_Anim_Spinout_Right, HASH_Anim_Flipout, HASH_Anim_Shunt_Back_Hard }
};  // 0x00BAB768

// A selector state (flag 1) under the given state hash and name.
AnimationStateCollision::AnimationStateCollision(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateCollision::GetCollisionAnim(int variant)
{
	const unsigned int flags = m_pParams->m_request.m_all;

	if (flags & kCollisionFlag_Front)
	{
		return g_collisionAnimTable[variant][2];
	}
	if (flags & kCollisionFlag_Back)
	{
		return g_collisionAnimTable[variant][3];
	}
	if (flags & kCollisionFlag_Left)
	{
		return g_collisionAnimTable[variant][0];
	}
	if (flags & kCollisionFlag_Right)
	{
		return g_collisionAnimTable[variant][1];
	}
	return kNoAnim;
}

// The collision animation, when the vehicle's animator has this state and is free for it (no
// state above the first, or this state on top and just entered) and the state has the animation.
int AnimationStateCollision::SelectAnimToPlay()
{
	const RacerAnimParams* const params = m_pParams;
	if (params != 0)
	{
		const unsigned int flags = params->m_request.m_all;
		if ((flags & kCollisionFlag_Any) != 0)
		{
			const int anim = GetCollisionAnim((flags >> kCollisionVariantShift) & kCollisionVariantMask);

			Animator* const owner = m_pAnimator;
			if (owner == 0 || owner->m_pVehicleAnimator == 0)
			{
				return anim;
			}

			// the vehicle's state registered under this state's own name hash
			const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(m_hash);
			AnimationStateSelector* const state =
				static_cast<AnimationStateSelector*>(owner->m_pVehicleAnimator->GetAnimationState(hash));
			if (state != 0)
			{
				Animator* const vehicle = m_pAnimator->m_pVehicleAnimator;
				if (vehicle->m_stateIndex <= 0 ||
					(vehicle->GetTopQueuedStateHash() == m_hash && vehicle->m_entering == 1))
				{
					if (state->GetStreamIndex(anim) >= 0)
					{
						return anim;
					}
				}
			}
		}
	}
	return kNoAnim;
}

AnimationStateCollision::~AnimationStateCollision()
{
}

float AnimationStateCollision::GetQueueTime()
{
	float queueTime = -1.0f;

	const int anim = SelectAnimToPlay();
	if (anim != kNoAnim)
	{
		const int streamIndex = GetStreamIndex(anim);
		if (streamIndex >= 0)
		{
			queueTime = m_streamList[streamIndex]->m_queueTime;
		}
	}
	return queueTime;
}

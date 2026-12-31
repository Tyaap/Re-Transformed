#include "AnimationStateTransform.h"
#include "GameDatabase.h"
#include "GameConfig.h"
#include "RacerAnimParams.h"
#include "GenHashTable_AnimationHashes.h"
#include "VehicleAudioTweaks.h"

// One row of the two lookup tables: an animation is chosen when both keys match the owner.
struct TransformAnimEntry
{
	int keyA;
	int keyB;
	unsigned int animHash;  // value returned by SelectAnimToPlay
};

namespace
{
	const int kNoAnim = -1;
}

int gsNumViewerAnims = 6;  // 0x00BAC16C
int gsNumAnims = 6;  // 0x00BAC22C
TransformAnimEntry transform_anims[6] = {
	{ 0, 1, HASH_Anim_Transform_Car_Plane },
	{ 0, 2, HASH_Anim_Transform_Car_Boat },
	{ 1, 0, HASH_Anim_Transform_Plane_Car },
	{ 1, 2, HASH_Anim_Transform_Plane_Boat },
	{ 2, 1, HASH_Anim_Transform_Boat_Plane },
	{ 2, 0, HASH_Anim_Transform_Boat_Car }
};  // 0x00BAC298, used for every other event
TransformAnimEntry viewer_transform_anims[6] = {
	{ 0, 1, HASH_Anim_Transform_Car_Plane },
	{ 0, 2, HASH_Anim_Transform_Car_Boat },
	{ 1, 0, HASH_Anim_Transform_Plane_Car },
	{ 1, 2, HASH_Anim_Transform_Plane_Boat },
	{ 2, 1, HASH_Anim_Transform_Boat_Plane },
	{ 2, 0, HASH_Anim_Transform_Boat_Car }
};  // 0x00BAC2E0, used for the ApprovalsViewer event

AnimationStateTransform::AnimationStateTransform(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateTransform::SelectAnimToPlay()
{
	const RacerAnimParams* const params = m_pParams;
	if (params == 0)
	{
		return kNoAnim;
	}

	int count = gsNumAnims;
	if (GameConfig_IsApprovalsViewerEvent())
	{
		count = gsNumViewerAnims;
	}

	for (int i = 0; i < count; i++)
	{
		if (GameConfig_IsApprovalsViewerEvent())
		{
			if (viewer_transform_anims[i].keyA == params->m_current.m_previousVehicle &&
				viewer_transform_anims[i].keyB == params->m_current.m_nextVehicle)
			{
				return viewer_transform_anims[i].animHash;
			}
		}
		else
		{
			if (transform_anims[i].keyA == params->m_previous.m_vehicleType &&
				transform_anims[i].keyB == params->m_current.m_vehicleType)
			{
				return transform_anims[i].animHash;
			}
		}
	}
	return kNoAnim;
}

bool AnimationStateTransform::SelectNewAnimByPriority()
{
	const int previousStream = m_currentStream;
	const int stream = GetStreamIndex(SelectAnimToPlay());
	return stream != previousStream && stream != -1;
}

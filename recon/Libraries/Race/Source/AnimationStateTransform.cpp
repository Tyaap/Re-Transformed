// Identifiers that are not from the matched symbols are
// descriptive guesses: TransformAnimEntry and its members, the g_* globals,
// GameConfig_IsApprovalsViewerEvent (requested name for FUN_006A7460), the k* constants
// and all locals. What the four owner values compared against the tables mean is not known;
// the names only say which table they are used with.
// GenHashTable_AnimationHashes is only forward declared in Types.h; this file gives it a local stand-in definition of that size (one 32-bit hash) to be able to define the constructor (same as AnimationStateSuperSonic.cpp). Remove it once the real definition exists.
#include "AnimationStateTransform.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GameConfig.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// One row of the two lookup tables: an animation is chosen when both keys match the owner.
struct TransformAnimEntry
{
	int keyA;
	int keyB;
	int animHash;       // value returned by SelectAnimToPlay
};

// The GameConfig instance. Its first member is the event pointer stored by
// GameConfig::SetEventInfo (result of GameDatabase::GetEvent); the first dword of the event is
// compared with 0x1D31179F here and in several other files.

int g_transformAnimTableSpecialCount = 6;              // 0x00BAC16C
int g_transformAnimTableCount = 6;                     // 0x00BAC22C
TransformAnimEntry g_transformAnimTable[6] = {
	{ 0, 1, -1394068446 },
	{ 0, 2, 1923188258 },
	{ 1, 0, -848716304 },
	{ 1, 2, -1072821917 },
	{ 2, 1, 1550939005 },
	{ 2, 0, -1208051957 }
};         // 0x00BAC298, used for every other event
TransformAnimEntry g_transformAnimTableSpecial[6] = {
	{ 0, 1, -1394068446 },
	{ 0, 2, 1923188258 },
	{ 1, 0, -848716304 },
	{ 1, 2, -1072821917 },
	{ 2, 1, 1550939005 },
	{ 2, 0, -1208051957 }
};  // 0x00BAC2E0, used for the ApprovalsViewer event

namespace
{
	const int kNoAnim = -1;
}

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

	int count = g_transformAnimTableCount;
	if (GameConfig_IsApprovalsViewerEvent())
	{
		count = g_transformAnimTableSpecialCount;
	}

	for (int i = 0; i < count; i++)
	{
		if (GameConfig_IsApprovalsViewerEvent())
		{
			if (g_transformAnimTableSpecial[i].keyA == params->m_current.m_previousVehicle &&
				g_transformAnimTableSpecial[i].keyB == params->m_current.m_nextVehicle)
			{
				return g_transformAnimTableSpecial[i].animHash;
			}
		}
		else
		{
			if (g_transformAnimTable[i].keyA == params->m_previous.m_vehicleType &&
				g_transformAnimTable[i].keyB == params->m_current.m_vehicleType)
			{
				return g_transformAnimTable[i].animHash;
			}
		}
	}
	return kNoAnim;
}

bool AnimationStateTransform::SelectNewAnimByPriority()
{
	const int previousStream = m_currentStream;
	const int stream = GetStreamIndex(SelectAnimToPlay());
	if (stream != previousStream && stream != -1)
	{
		return true;
	}
	return false;
}

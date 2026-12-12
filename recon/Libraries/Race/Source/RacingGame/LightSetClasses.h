#pragma once
// The light set info's records (Track_LightSetInfo.cpp): the light set table entry a transition pair keeps per folder,
// a transition type's list of pairs and the map from a window to the pair it is blending.
class TrackTransitionPair;
class SeNodeBase;
class SeWindowNode;
#include <map>

// a light set transition's start or end marker while the pairs are made (12 bytes)
struct LightSet
{
	float m_distance; // +0x00 the marker's track distance
	unsigned int m_uid; // +0x04 its node's uid
	SeNodeBase* m_pNode; // +0x08 its node
};

// a light set of a transition list's table (12 bytes): the hash of its name and the windows that
// have its folder hidden or shown (render bits)
struct FolderSetFlags
{
	FolderSetFlags() : m_disabledWindows(0), m_enabledWindows(0)
	{
	}

	unsigned int m_nameHash; // +0x00
	unsigned int m_disabledWindows; // +0x04
	unsigned int m_enabledWindows; // +0x08
};

// a transition type's pairs (an array new of 0x8C-byte pairs, the count before the first) and its
// light set table (two entries per pair, m_setCount of them used); destroying it clears it
struct LightSetData
{
	LightSetData()  // 0x008621C0
	{
		m_pPairs = 0;
		m_pSets = 0;
		m_count = 0;
		m_setCount = 0;
	}

	~LightSetData()
	{
		Flush();
	}

	void Flush();  // 0x00865180
	void SetCount(unsigned int count);  // 0x00865620

	// the table entry of a light set's name hash, added when there is none
	FolderSetFlags* GetFolder(unsigned int hash)
	{
		for (unsigned int i = 0; i < m_setCount; ++i)
		{
			if (m_pSets[i].m_nameHash == hash)
			{
				return &m_pSets[i];
			}
		}
		FolderSetFlags* const flags = &m_pSets[m_setCount];
		++m_setCount;
		flags->m_nameHash = hash;
		return flags;
	}

	unsigned int m_count; // +0x00
	unsigned int m_setCount; // +0x04
	TrackTransitionPair* m_pPairs; // +0x08
	FolderSetFlags* m_pSets; // +0x0C
};

// the pair blending into a window, its blend and the window's current set hash
struct TrackTransitionPairInfo
{
	TrackTransitionPair* m_pPair;
	float m_blend;
	unsigned int m_set;
	// Not in the original: the racer's track distance at the update, the update it was taken in
	// (SeTickRate::g_slowUpdates), and how fast the blend is moving (per second) so the frame draws it at its time
	float m_distance;
	unsigned int m_tick;
	float m_rate;
};
typedef std::map<SeWindowNode*, TrackTransitionPairInfo> LightSetWindowMap;

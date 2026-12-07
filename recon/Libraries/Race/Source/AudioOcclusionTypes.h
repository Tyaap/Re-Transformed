#pragma once
// Hand-written. The occluded sounds of AudioOcclusionManager (Libraries/Race/Source/Audio_Occlusion.cpp),
// held in a Se_TSortedDataArray<OcclusionSound> (the PC code never sorts it; its destructor still frees
// the index list).
// Known: the sizes, the members the functions use and the original's OcclusionSound::Update and
// CompareLessThan. Guessed: the member names. Not verified against the running game.
#include "SeCore/Common/Se_TSortedDataArray.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <float.h>

class SeInstanceTransformNode;

class OcclusionSound
{
public:
	// what owns the sound (m_kind); Guessed: the names, from the senders
	enum Kind
	{
		kKind_Weapon,
		kKind_Racer,
		kKind_RacerOther
	};

	OcclusionSound(void* owner, SeInstanceTransformNode* node, int kind)
		: m_owner(owner), m_node(node), m_kind(kind), m_wanted(FLT_MAX), m_obstruction(0.0f), m_current(0.0f), m_distance(0.0f)
	{
	}
	OcclusionSound(const OcclusionSound& other)
		: m_owner(other.m_owner), m_node(other.m_node)
	{
		m_current = other.m_current;
		m_kind = other.m_kind;
		m_wanted = other.m_wanted;
		m_obstruction = other.m_obstruction;
		m_current = other.m_current;
		m_distance = other.m_distance;
	}

	void Update();  // 0x0080EB80

	// the sort order: true when this sound goes behind `other` (the lower wanted occlusion first, then the
	// nearer)
	inline bool CompareLessThan(const OcclusionSound& other) const
	{
		if (m_wanted < other.m_wanted)
		{
			return false;
		}
		if (m_wanted > other.m_wanted)
		{
			return true;
		}
		return m_distance >= other.m_distance;
	}

	void* m_owner;                              // +0x00
	SeInstanceTransformNode* m_node;          // +0x04
	int m_kind;                                 // +0x08
	float m_wanted;                             // +0x0C
	float m_obstruction;                        // +0x10
	float m_current;                            // +0x14
	float m_distance;                           // +0x18
};

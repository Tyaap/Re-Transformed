#pragma once

class SeInstanceTransformNode;
// Hand-written. A sound registered with the distance mixing (AudioDistanceBaseMixing's sound array, 0x14 bytes): its owner, node and mix
// type, a distance (FLT_MAX when added) and the squared distance to the listener.
// Guessed: the names; the members are copied one by one when the array grows, as a written copy constructor does.

struct MixEntry
{
	void* m_owner;                  // +0x00
	SeInstanceTransformNode* m_node;  // +0x04
	unsigned int m_mixType;         // +0x08
	float m_distance;               // +0x0C
	float m_distanceSq;             // +0x10 the squared distance to the listener (Update keeps the nearest per mix type)

	void UpdateDistanceSq();        // 0x0080F890

	MixEntry()
	{
	}
	MixEntry(const MixEntry& other)
		: m_owner(other.m_owner), m_node(other.m_node), m_mixType(other.m_mixType), m_distance(other.m_distance),
		m_distanceSq(other.m_distanceSq)
	{
	}
};

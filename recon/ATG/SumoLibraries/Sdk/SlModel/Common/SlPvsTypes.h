#pragma once
// Hand-written: the node of the k-d tree SlPvsData keeps of its volumes (SlPvsData::GetPvsVolume
// 0x00426170): 12 bytes; the axis it splits on cycles x, y, z with the depth.
// Not verified against the running game. The names are descriptive.

struct SlPvsTreeNode
{
	float m_split;                          // +0x00 the value the axis is split at
	short m_low;                            // +0x04 the child below the split (-1: a leaf)
	short m_high;                           // +0x06 the child at or above it (a leaf: its volume count)
	const int* m_pVolumes;                  // +0x08 a leaf's volume indices
};

class SlPvsData;

// the visibility data loaded (set and cleared by its resource handlers)
extern SlPvsData* g_SeVisibilityData;                                  // 0x00E9A468

#include "SlMemory/Common/SlMemory.h"
#include "SlPvsData.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

SlPvsData* g_SeVisibilityData;                                        // 0x00E9A468

int SlPvsData::GetPvsVolume(const SlSimdMath::SlVector4& point) const
{
	using namespace SlSimdMath;
	const SlPvsTreeNode* const tree = m_pTree;
	const SlPvsTreeNode* node = tree;
	unsigned int axis = 0;
	while (node->m_low != -1)
	{
		const SlVec at(point);
		const SlVec split = _mm_load_ss(&node->m_split);
		SlVec value = at;
		switch (axis)
		{
		case 0:
			break;
		case 1:
			value = SplatY(at);
			break;
		case 2:
			value = SplatZ(at);
			break;
		default:
			value = SplatW(at);
			break;
		}
		const short child = value.X() < split.X() ? node->m_low : node->m_high;
		node = tree + child;
		axis = (axis + 1) % 3;
	}
	// the largest of the volumes holding the point (its box is the unit cube about the origin in the volume's frame)
	int best = -1;
	SlVector4 largest = SimdFloat(0.0f);
	const int count = node->m_high;
	const int* const volumes = node->m_pVolumes;
	const SlVec low = SlVec::Zero() - SlVec(cHalf);
	const SlVec diagonal(1.0f, 1.0f, 1.0f, 0.0f);
	const SlVec at(point);
	const SlVec x = SplatX(at);
	const SlVec y = SplatY(at);
	const SlVec z = SplatZ(at);
	for (unsigned int i = 0; i < static_cast<unsigned int>(count); ++i)
	{
		const int volume = volumes[i];
		const SlSimdMath::SlMatrix4& m = m_pVolumeTransforms[volume];
		const SlVec local = SlVec(m.row[1]) * y + x * SlVec(m.row[0]) + (SlVec(m.row[2]) * z + SlVec(m.row[3]));
		if ((MoveMask(And(CmpLe(low, local), CmpLt(local, SlVec(cHalf)))) & 7) == 7)
		{
			const SlVec extent = SplatY(diagonal) * SlVec(m.row[1]) + SplatX(diagonal) * SlVec(m.row[0]) + SplatZ(diagonal) * SlVec(m.row[2]);
			SlVector4 size;
			size = LengthSq3(extent);
			if (SlSimdMath::SlVec(size).X() > SlSimdMath::SlVec(largest).X())
			{
				best = volume;
				largest = size;
			}
		}
	}
	return best;
}

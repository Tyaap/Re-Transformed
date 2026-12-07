// CRI M2V: motion compensation (a macroblock's prediction plus its blocks).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

extern "C"
{
	void M2VPRD_FormPredictions(MpvM2v* m2v, int x, int y);

	// A macroblock's picture: its prediction unless it is intra, then its coded blocks added.
	void M2VMC_MacroBlock(MpvM2v* m2v)
	{
		const unsigned int address = static_cast<unsigned int>(m2v->m_address);
		const unsigned int width = static_cast<unsigned int>(m2v->m_mbWidth);
		const int x = static_cast<int>(address % width << 4);
		const int y = static_cast<int>(address / width << 4);
		if ((m2v->m_macroblockType & 4) == 0)
		{
			M2VPRD_FormPredictions(m2v, x, y);
		}
		if (m2v->m_codedBlocks != 0)
		{
			m2v->m_addBlocks(m2v, x, y);
		}
	}

	// the dual prime vectors from the parities' common vector (ISO 13818-2 7.6.3.6: 1 top field,
	// 3 frame picture)
	void Dual_Prime_Arithmetic(MpvM2v* m2v, int (*dmv)[2], const int* dmvector, int mvx, int mvy)
	{
		if (m2v->m_pictureStructure == 3)
		{
			if (m2v->m_topFieldFirst != 0)
			{
				dmv[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
				dmv[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
				dmv[1][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
				dmv[1][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
			}
			else
			{
				dmv[0][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
				dmv[0][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
				dmv[1][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
				dmv[1][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
			}
		}
		else
		{
			dmv[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
			dmv[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1];
			if (m2v->m_pictureStructure == 1)
			{
				--dmv[0][1];
			}
			else
			{
				++dmv[0][1];
			}
		}
	}

	// The macroblocks skipped between `previous` and the current one: each is predicted without
	// coded blocks, with the state of the current macroblock put back afterwards.
	void M2VMC_Skipped(MpvM2v* m2v, int previous)
	{
		const int prediction = m2v->m_predictionType;
		const unsigned int weightClass = m2v->m_weightClass;
		const unsigned int codedBlocks = m2v->m_codedBlocks;
		const unsigned int current = m2v->m_address;
		const unsigned int macroblockType = m2v->m_macroblockType;
		m2v->m_codedBlocks = 0;
		if (m2v->m_pictureStructure == 3)
		{
			m2v->m_predictionType = 0;
		}
		else
		{
			const unsigned int select = m2v->m_pictureStructure == 2;
			m2v->m_predictionType = 1;
			m2v->m_fieldSelect[1] = select;
			m2v->m_fieldSelect[0] = select;
		}
		m2v->m_weightClass = m2v->m_pictureType != 1 ? 0 : 8;
		m2v->m_macroblockType = macroblockType & ~4u;
		for (unsigned int address = previous + 1; address < current; ++address)
		{
			m2v->m_address = address;
			M2VMC_MacroBlock(m2v);
		}
		m2v->m_address = current;
		m2v->m_macroblockType = macroblockType;
		m2v->m_predictionType = prediction;
		m2v->m_weightClass = weightClass;
		m2v->m_codedBlocks = codedBlocks;
	}
}  // extern "C"

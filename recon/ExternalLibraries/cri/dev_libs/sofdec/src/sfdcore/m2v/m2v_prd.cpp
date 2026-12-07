// CRI M2V: forming a macroblock's predictions from the reference pictures.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <string.h>

extern "C"
{
	void Dual_Prime_Arithmetic(MpvM2v* m2v, int (*dmv)[2], const int* dmvector, int mvx, int mvy);

	// The prediction of a macroblock (ISO 13818-2 7.6). The picture's weight class splits into the two fields' classes: 0
	// temporal, 1 average with the spatial prediction, 2 spatial only (no motion prediction for that field). Forward
	// prediction comes first; then a backward one is always averaged with it. The motion types: in a frame picture 0 frame,
	// 1 field, 2 dual prime; in a field picture 1 field, 2 dual prime, 3 16x8.
	void M2VPRD_FormPredictions(MpvM2v* m2v, int x, int y)
	{
		enum
		{
			kMacroblock_Intra = 4,
			kMacroblock_Backward = 0x10,
			kMacroblock_Forward = 0x20,
			kPicture_P = 2,
			kStructure_BottomField = 2,
			kStructure_Frame = 3
		};

		int pmv[8];
		memcpy(pmv, m2v->m_pmv, sizeof(pmv));
		const int weightClass = static_cast<int>(m2v->m_weightClass);
		int weightTop = weightClass % 3;
		int weightBottom = weightClass / 3;
		unsigned char** const current = m2v->m_currentFrame;
		unsigned char** const forward = m2v->m_forwardReference;
		unsigned char** const backward = m2v->m_backwardReference;
		const bool hasForward = (m2v->m_macroblockType & kMacroblock_Forward) != 0;
		const int motion = m2v->m_predictionType;

		if (hasForward || m2v->m_pictureType == kPicture_P)
		{
			if (m2v->m_pictureStructure == kStructure_Frame)
			{
				if (motion == 0 || !hasForward)
				{
					if (weightTop < 2)
					{
						if (weightTop == weightBottom)
						{
							m2v->m_formPrediction(m2v, forward, 0, current, 0, 0, 0, 16, 16, x, y, pmv[0], pmv[1], weightTop);
							weightTop = 2;
							weightBottom = 2;
						}
						else
						{
							m2v->m_formPrediction(m2v, forward, 0, current, 0, 0, 1, 16, 8, x, y, pmv[0], pmv[1], weightTop);
						}
					}
					if (weightBottom < 2)
					{
						m2v->m_formPrediction(m2v, forward, 1, current, 1, 0, 1, 16, 8, x, y, pmv[0], pmv[1], weightBottom);
					}
				}
				else if (motion == 1)
				{
					const int fieldY = y >> 1;
					if (weightTop < 2)
					{
						m2v->m_formPrediction(m2v, forward, m2v->m_fieldSelect[0], current, 0, 1, 1, 16, 8, x, fieldY, pmv[0], pmv[1] >> 1, weightTop);
					}
					if (weightBottom < 2)
					{
						m2v->m_formPrediction(m2v, forward, m2v->m_fieldSelect[2], current, 1, 1, 1, 16, 8, x, fieldY, pmv[4], pmv[5] >> 1, weightBottom);
					}
				}
				else if (motion == 2)
				{
					const int fieldY = y >> 1;
					const int fieldVectorY = pmv[1] >> 1;
					int dmv[2][2];
					Dual_Prime_Arithmetic(m2v, dmv, m2v->m_dmvector, pmv[0], fieldVectorY);
					if (weightTop < 2)
					{
						m2v->m_formPrediction(m2v, forward, 0, current, 0, 1, 1, 16, 8, x, fieldY, pmv[0], fieldVectorY, 0);
						m2v->m_formPrediction(m2v, forward, 1, current, 0, 1, 1, 16, 8, x, fieldY, dmv[0][0], dmv[0][1], 1);
					}
					if (weightBottom < 2)
					{
						m2v->m_formPrediction(m2v, forward, 1, current, 1, 1, 1, 16, 8, x, fieldY, pmv[0], fieldVectorY, 0);
						m2v->m_formPrediction(m2v, forward, 0, current, 1, 1, 1, 16, 8, x, fieldY, dmv[1][0], dmv[1][1], 1);
					}
				}
				else
				{
					++m2v->m_vectorsClamped;
				}
			}
			else
			{
				const unsigned int currentField = m2v->m_pictureStructure == kStructure_BottomField;
				// a P picture's second field can predict from the first field of its own frame
				unsigned char** reference = forward;
				if (m2v->m_pictureType == kPicture_P && m2v->m_secondField != 0 && currentField != m2v->m_fieldSelect[0])
				{
					reference = backward;
				}
				if (motion == 1 || !hasForward)
				{
					if (weightTop < 2)
					{
						m2v->m_formPrediction(m2v, reference, m2v->m_fieldSelect[0], current, 0, 1, 1, 16, 16, x, y, pmv[0], pmv[1], weightTop);
					}
				}
				else if (motion == 3)
				{
					if (weightTop < 2)
					{
						m2v->m_formPrediction(m2v, reference, m2v->m_fieldSelect[0], current, 0, 1, 1, 16, 8, x, y, pmv[0], pmv[1], weightTop);
						unsigned char** lower = forward;
						if (m2v->m_pictureType == kPicture_P && m2v->m_secondField != 0 && currentField != m2v->m_fieldSelect[2])
						{
							lower = backward;
						}
						m2v->m_formPrediction(m2v, lower, m2v->m_fieldSelect[2], current, 0, 1, 1, 16, 8, x, y + 8, pmv[4], pmv[5], weightTop);
					}
				}
				else if (motion == 2)
				{
					unsigned char** const opposite = m2v->m_secondField != 0 ? backward : forward;
					int dmv[2][2];
					Dual_Prime_Arithmetic(m2v, dmv, m2v->m_dmvector, pmv[0], pmv[1]);
					m2v->m_formPrediction(m2v, forward, currentField, current, 0, 1, 1, 16, 16, x, y, pmv[0], pmv[1], 0);
					m2v->m_formPrediction(m2v, opposite, currentField == 0, current, 0, 1, 1, 16, 16, x, y, dmv[0][0], dmv[0][1], 1);
				}
				else
				{
					++m2v->m_vectorsClamped;
				}
			}
			weightTop = 1;
			weightBottom = 1;
		}

		if ((m2v->m_macroblockType & kMacroblock_Backward) == 0)
		{
			return;
		}
		if (m2v->m_pictureStructure == kStructure_Frame)
		{
			if (motion == 0)
			{
				if (weightTop < 2)
				{
					if (weightTop == weightBottom)
					{
						m2v->m_formPrediction(m2v, backward, 0, current, 0, 0, 0, 16, 16, x, y, pmv[2], pmv[3], weightTop);
						return;
					}
					m2v->m_formPrediction(m2v, backward, 0, current, 0, 0, 1, 16, 8, x, y, pmv[2], pmv[3], weightTop);
				}
				if (weightBottom < 2)
				{
					m2v->m_formPrediction(m2v, backward, 1, current, 1, 0, 1, 16, 8, x, y, pmv[2], pmv[3], weightBottom);
				}
			}
			else
			{
				const int fieldY = y >> 1;
				if (weightTop < 2)
				{
					m2v->m_formPrediction(m2v, backward, m2v->m_fieldSelect[1], current, 0, 1, 1, 16, 8, x, fieldY, pmv[2], pmv[3] >> 1, weightTop);
				}
				if (weightBottom < 2)
				{
					m2v->m_formPrediction(m2v, backward, m2v->m_fieldSelect[3], current, 1, 1, 1, 16, 8, x, fieldY, pmv[6], pmv[7] >> 1, weightBottom);
				}
			}
		}
		else if (motion == 1)
		{
			m2v->m_formPrediction(m2v, backward, m2v->m_fieldSelect[1], current, 0, 1, 1, 16, 16, x, y, pmv[2], pmv[3], weightTop);
		}
		else if (motion == 3)
		{
			m2v->m_formPrediction(m2v, backward, m2v->m_fieldSelect[1], current, 0, 1, 1, 16, 8, x, y, pmv[2], pmv[3], weightTop);
			m2v->m_formPrediction(m2v, backward, m2v->m_fieldSelect[3], current, 0, 1, 1, 16, 8, x, y + 8, pmv[6], pmv[7], weightTop);
		}
		else
		{
			++m2v->m_vectorsClamped;
		}
	}
}  // extern "C"

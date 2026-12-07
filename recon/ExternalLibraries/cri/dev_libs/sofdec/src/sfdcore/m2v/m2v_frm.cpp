// CRI M2V: a picture's slices and macroblocks (ISO/IEC 13818-2 6.2.4, 6.2.5).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <string.h>

// one VLC table entry: the code's length and what it decodes to
struct M2vVlc
{
	signed char length;
	signed char value;
};

// the VLC tables, each indexed by the next n bits (zero: nothing in the exe fills them)
struct M2vVlcTables
{
	M2vVlc mbTypeSpatialI[0x10];      // +0x0000 4-bit index
	M2vVlc codedBlockPattern[0x200];  // +0x0020 9-bit
	M2vVlc motionCode[0x800];         // +0x0420 11-bit
	M2vVlc dmvector[0x8];             // +0x1420 2-bit (the rest unused)
	M2vVlc mbTypeSnr[0x8];            // +0x1430 3-bit
	M2vVlc mbTypeP[0x40];             // +0x1440 6-bit
	M2vVlc mbAddrInc[0x800];          // +0x14C0 11-bit
	M2vVlc mbTypeSpatialB[0x200];     // +0x24C0 9-bit
	M2vVlc mbTypeB[0x40];             // +0x28C0 6-bit
	M2vVlc mbTypeSpatialP[0x80];      // +0x2940 7-bit
	M2vVlc mbTypeI[0x4];              // +0x2A40 2-bit
};

extern "C"
{
	M2vVlcTables g_mpvm2v_Tables;                                          // 0x00FDCEC0
	// the spatial-temporal weight classes by the weight code table index (1 .. 3) and the code
	extern const unsigned char g_mpvm2v_WeightClasses[3][4] = { { 6, 3, 7, 4 },{ 2, 1, 5, 4 },{ 2, 5, 7, 4 } };   // 0x00A5E758
	// the weight class table by the weight class
	extern const unsigned char g_mpvm2v_WeightClassTables[12] = { 0, 1, 2, 1, 1, 2, 3, 3, 4, 0, 0, 0 };   // 0x00A5E764
	// the quantiser scales by q_scale_type (linear, non-linear) and quantiser_scale_code
	extern const unsigned char g_mpvm2v_QuantiserScale[2][32] =
	{
		{ 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62 },
		{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 72, 80, 88, 96, 104, 112 }
	};    // 0x00A5E770
}

extern "C"
{
	// the DC predictors reset to the value for the intra DC precision
	void resetDcDctPred(MpvM2v* m2v)
	{
		const unsigned int value = m2v->m_dcReset;
		m2v->m_dcPredictors[2] = value;
		m2v->m_dcPredictors[1] = value;
		m2v->m_dcPredictors[0] = value;
	}

	// the motion vector predictors cleared
	void resetVector(MpvM2v* m2v)
	{
		for (int i = 0; i < 8; ++i)
		{
			m2v->m_pmv[i] = 0;
			m2v->m_vector[i] = 0;
		}
	}

	// a frame picture's motion type (field, frame or dual prime): the vectors, their format, the
	// prediction's kind
	void calcFrameMotionType(MpvM2v* m2v)
	{
		switch (m2v->m_frameMotionType)
		{
		case 1:
			m2v->m_predictionType = 1;
			m2v->m_dmv = 0;
			m2v->m_motionVectorCount = 2 - (1 < m2v->m_weightClassTable ? 1 : 0);
			m2v->m_mvFormat = 1;
			break;
		case 2:
			m2v->m_predictionType = 0;
			m2v->m_mvFormat = 0;
			m2v->m_dmv = 0;
			m2v->m_motionVectorCount = 1;
			break;
		case 3:
			m2v->m_predictionType = 2;
			m2v->m_dmv = 1;
			m2v->m_motionVectorCount = 1;
			m2v->m_mvFormat = 1;
			break;
		}
	}

	// a field picture's motion type (field, 16x8 or dual prime)
	void calcFieldMotionType(MpvM2v* m2v)
	{
		const int type = m2v->m_fieldMotionType;
		switch (type)
		{
		case 1:
			m2v->m_predictionType = 1;
			m2v->m_dmv = 0;
			m2v->m_motionVectorCount = 1;
			m2v->m_mvFormat = 1;
			break;
		case 2:
			m2v->m_predictionType = 3;
			m2v->m_dmv = 0;
			m2v->m_motionVectorCount = 2;
			m2v->m_mvFormat = 1;
			break;
		case 3:
			m2v->m_predictionType = 2;
			m2v->m_dmv = 1;
			m2v->m_motionVectorCount = 1;
			m2v->m_mvFormat = 1;
			break;
		}
	}

	// a motion vector from its code and residual (by the f_code's size), added to its predictor and
	// wrapped to the range
	void mpvm2v_DecodeMotionVector(MpvM2v* m2v, int r, int s, int t)
	{
		const int index = (s + r * 2) * 2 + t;
		int delta = m2v->m_motionCode[index];
		const int scale = 1 << (m2v->m_fCode[s * 2 + t] - 1);
		if (scale != 1 && delta != 0)
		{
			const int residual = static_cast<int>(m2v->m_motionResidual[index]);
			if (delta < 0)
			{
				delta = (-1 - residual) - (-1 - delta) * scale;
			}
			else
			{
				delta = residual + 1 + (delta - 1) * scale;
			}
		}
		// a field vector's vertical part in a frame picture: the predictor is kept in frame units
		int halved;
		int predictor;
		if (m2v->m_mvFormat == 1 && t == 1 && m2v->m_pictureStructure == 3)
		{
			predictor = m2v->m_pmv[(s + r * 2) * 2 + 1] >> 1;
			halved = 1;
		}
		else
		{
			predictor = m2v->m_pmv[index];
			halved = 0;
		}
		int& vector = m2v->m_vector[index];
		vector = delta + predictor;
		if (vector < scale * -0x10)
		{
			vector += scale * 0x20;
		}
		if (scale * 0x10 - 1 < vector)
		{
			vector += scale * -0x20;
		}
		if (halved != 0)
		{
			m2v->m_pmv[index] = vector * 2;
		}
		else
		{
			m2v->m_pmv[index] = vector;
		}
	}

	// the blocks coded in the macroblock: all six for an intra macroblock, else by the pattern
	void mpvm2v_SetCodedBlocks(MpvM2v* m2v)
	{
		unsigned int& coded = m2v->m_codedBlocks;
		const unsigned int type = m2v->m_macroblockType;
		if ((type & 4) != 0)
		{
			coded = 0x3F;
			return;
		}
		coded = 0;
		if ((type & 8) != 0)
		{
			const unsigned int pattern = m2v->m_codedBlockPattern;
			if ((pattern & 0x20) != 0)
			{
				coded = 1;
			}
			if ((pattern & 0x10) != 0)
			{
				coded |= 2;
			}
			if ((pattern & 8) != 0)
			{
				coded |= 4;
			}
			if ((pattern & 4) != 0)
			{
				coded |= 8;
			}
			if ((pattern & 2) != 0)
			{
				coded |= 0x10;
			}
			if ((pattern & 1) != 0)
			{
				coded |= 0x20;
			}
		}
	}

	void calcMotionType(MpvM2v* m2v)
	{
		if (m2v->m_pictureStructure == 3)
		{
			calcFrameMotionType(m2v);
			return;
		}
		calcFieldMotionType(m2v);
	}
}  // extern "C"

// The slice and macroblock layers (ISO/IEC 13818-2 6.2.4, 6.2.5).
//
// The bit reader (+0xC54): `current` holds the next bits from its top, `next` the following word,
// `used` how many bits of `next`'s predecessor are consumed (0 .. 31), `data` the word after
// `next` (words are big-endian). The slice decoder keeps it while it reads the slice header, the
// macroblock decoder and the block decoders read and advance it in turn.
//
// The VLC tables (0x00FDCEC0; .bss that no code or data reference writes) give, per index (the next n bits), the code's
// length and what it decodes to; an invalid code's entry has the length of nothing and a value
// that marks it (counted as an error, nothing consumed).

namespace
{
	const int kStateSliceHeader = 4;
	const int kStateMacroblockHeader = 5;
	const int kStateBlocks = 6;
	const int kPictureI = 1;
	const int kPictureP = 2;
	const int kPictureB = 3;
	const int kFramePicture = 3;
	const int kBottomField = 2;

	// macroblock_type's flags
	const unsigned int kMbQuant = 0x40;
	const unsigned int kMbMotionForward = 0x20;
	const unsigned int kMbMotionBackward = 0x10;
	const unsigned int kMbPattern = 8;
	const unsigned int kMbIntra = 4;
	const unsigned int kMbWeightCodeFlag = 2;
	const unsigned int kMbWeightClasses = 1;

	// the VLC tables' invalid entries' values
	const int kInvalidIncrement = 0x24;
	const int kIncrementStuffing = 0x22;
	const int kInvalidMbType = 0x7F;
	const int kInvalidCode = -0x80;
	const unsigned int kIncrementEscapeCode = 8;           // 0000 0001 000

	const int kChunkReserve = 0x800;

	// the next big-endian word, a byte at a time (the first byte sign-extended), the pointer walked past it
#define MPV_READ32(dst, q)                \
    dst = static_cast<signed char>(*(q)++); \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;              \
    dst = dst << 8 | *(q)++;
}

extern "C"
{
	// one macroblock: its header, then its blocks (intra or not); 0, or -1 on an error (the decoder's
	// errors counted, the reader left at the macroblock's start)
	unsigned int mpvm2v_DecodeMacroblocks(MpvM2v* m2v)
	{
		const int state = m2v->m_state;
		m2v->m_state = kStateMacroblockHeader;
		++m2v->m_macroblockCounts[m2v->m_pictureType];
		const int previous = m2v->m_address;
		M2vBits bits = m2v->m_bits;
		{
			// the address increment: escapes add 33 each
			for (;;)
			{
				if ((bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21) != kIncrementEscapeCode)
				{
					break;
				}
				if (bits.used + 11 < 32)
				{
					m2v->m_escape = bits.current >> 21;
					bits.current <<= 11;
					bits.used += 11;
				}
				else
				{
					bits.used -= 21;
					if (bits.used == 0)
					{
						m2v->m_escape = bits.current >> 21;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_escape = (bits.next >> (11 - bits.used) | bits.current) >> 21;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				m2v->m_address += 33;
				if (m2v->m_mbWidth != 0 && m2v->m_mbHeight != 0 && m2v->m_address >= m2v->m_mbHeight * m2v->m_mbWidth)
				{
					++m2v->m_errors;
					return 0xFFFFFFFF;
				}
			}
			const M2vVlc& entry = g_mpvm2v_Tables.mbAddrInc[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
			if (entry.value == kInvalidIncrement)
			{
				++m2v->m_errors;
			}
			else
			{
				bits.used += entry.length;
				if (bits.used < 32)
				{
					bits.current <<= entry.length;
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			m2v->m_increment = entry.value;
			const int increment = m2v->m_increment;
			if (increment == kInvalidIncrement || increment == kIncrementStuffing)
			{
				++m2v->m_errors;
				return 0xFFFFFFFF;
			}
			m2v->m_address += increment;
			const int width = m2v->m_mbWidth;
			const int address = m2v->m_address;
			if (m2v->m_mbWidth != 0 && m2v->m_mbHeight != 0 && m2v->m_address >= m2v->m_mbHeight * m2v->m_mbWidth)
			{
				++m2v->m_errors;
				return 0xFFFFFFFF;
			}
			// past the slice's first macroblock: the row must not change; skipped macroblocks reset
			// the predictors and are passed on
			if (state != kStateSliceHeader)
			{
				if (width != 0 && address / width != previous / width)
				{
					++m2v->m_errors;
					return 0xFFFFFFFF;
				}
				if (static_cast<unsigned int>(address - previous) > 1)
				{
					resetDcDctPred(m2v);
					if (m2v->m_pictureType == kPictureP)
					{
						resetVector(m2v);
					}
					M2VMC_Skipped(m2v, previous);
					mpvdec_EndRowRange(m2v);
				}
			}
			m2v->m_beginMacroblock(m2v);
			m2v->m_column = m2v->m_address % m2v->m_mbWidth;
			// macroblock_type
			const M2vVlc* table;
			int indexBits;
			bool known = true;
			if (m2v->m_scalableExtension == 1 && m2v->m_scalableMode == 2)
			{
				table = g_mpvm2v_Tables.mbTypeSnr;
				indexBits = 3;
			}
			else
			{
				const bool spatial = m2v->m_scalableExtension == 1 && m2v->m_scalableMode == 1 &&
					m2v->m_spatialLowerLayer == 1;
				switch (m2v->m_pictureType)
				{
				case kPictureI:
					table = spatial ? g_mpvm2v_Tables.mbTypeSpatialI : g_mpvm2v_Tables.mbTypeI;
					indexBits = spatial ? 4 : 2;
					break;
				case kPictureP:
					table = spatial ? g_mpvm2v_Tables.mbTypeSpatialP : g_mpvm2v_Tables.mbTypeP;
					indexBits = spatial ? 7 : 6;
					break;
				case kPictureB:
					table = spatial ? g_mpvm2v_Tables.mbTypeSpatialB : g_mpvm2v_Tables.mbTypeB;
					indexBits = spatial ? 9 : 6;
					break;
				default:
					known = false;
					break;
				}
			}
			if (known)
			{
				const M2vVlc& entry = table[(bits.used > 32 - indexBits ? bits.current >> (32 - indexBits) | bits.next >> (64 - indexBits - bits.used) : bits.current >> (32 - indexBits))];
				if (entry.value == kInvalidMbType)
				{
					++m2v->m_errors;
				}
				else
				{
					bits.used += entry.length;
					if (bits.used < 32)
					{
						bits.current <<= entry.length;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
				m2v->m_macroblockType = entry.value;
			}
			if (m2v->m_macroblockType == kInvalidMbType)
			{
				++m2v->m_errors;
				return 0xFFFFFFFF;
			}
			if ((m2v->m_macroblockType & kMbIntra) == 0)
			{
				resetDcDctPred(m2v);
			}
			if (m2v->m_concealmentVectors == 0 && (m2v->m_macroblockType & kMbIntra) != 0)
			{
				resetVector(m2v);
			}
			if (m2v->m_pictureType == kPictureP && (m2v->m_macroblockType & (kMbMotionForward | kMbIntra)) == 0)
			{
				// a P macroblock without motion: the zero vector, from the field of the same parity
				resetVector(m2v);
				m2v->m_fieldSelect[0] = m2v->m_pictureStructure == kBottomField ? 1 : 0;
			}
			const unsigned int type = m2v->m_macroblockType;
			if ((type & kMbPattern) == 0)
			{
				m2v->m_codedBlockPattern = 0;
			}
			// the spatial-temporal weight class
			if ((type & kMbWeightCodeFlag) == 0)
			{
				m2v->m_weightClass = (type & kMbWeightClasses) * 8;
			}
			else if (m2v->m_weightTableIndex != 0)
			{
				if (bits.used + 2 < 32)
				{
					m2v->m_weightCode = bits.current >> 30;
					bits.current <<= 2;
					bits.used += 2;
				}
				else
				{
					bits.used -= 30;
					if (bits.used == 0)
					{
						m2v->m_weightCode = bits.current >> 30;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_weightCode = (bits.next >> (2 - bits.used) | bits.current) >> 30;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				m2v->m_weightClass =
					g_mpvm2v_WeightClasses[m2v->m_weightTableIndex - 1][m2v->m_weightCode];
			}
			else
			{
				m2v->m_weightClass = 4;
			}
			m2v->m_weightClassTable = g_mpvm2v_WeightClassTables[m2v->m_weightClass];
			// frame_motion_type / field_motion_type (frame and field prediction by default)
			m2v->m_frameMotionType = 2;
			m2v->m_fieldMotionType = 1;
			if ((m2v->m_macroblockType & (kMbMotionForward | kMbMotionBackward)) != 0)
			{
				if (m2v->m_pictureStructure != kFramePicture)
				{
					if (bits.used + 2 < 32)
					{
						m2v->m_fieldMotionType = bits.current >> 30;
						bits.current <<= 2;
						bits.used += 2;
					}
					else
					{
						bits.used -= 30;
						if (bits.used == 0)
						{
							m2v->m_fieldMotionType = bits.current >> 30;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_fieldMotionType = (bits.next >> (2 - bits.used) | bits.current) >> 30;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
				}
				else if (m2v->m_framePredFrameDct == 0)
				{
					if (bits.used + 2 < 32)
					{
						m2v->m_frameMotionType = bits.current >> 30;
						bits.current <<= 2;
						bits.used += 2;
					}
					else
					{
						bits.used -= 30;
						if (bits.used == 0)
						{
							m2v->m_frameMotionType = bits.current >> 30;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_frameMotionType = (bits.next >> (2 - bits.used) | bits.current) >> 30;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
			calcMotionType(m2v);
			// dct_type
			if (m2v->m_pictureStructure == kFramePicture && m2v->m_framePredFrameDct == 0 &&
				(m2v->m_macroblockType & (kMbPattern | kMbIntra)) != 0)
			{
				if (bits.used + 1 < 32)
				{
					m2v->m_dctType = bits.current >> 31;
					bits.current <<= 1;
					bits.used += 1;
				}
				else
				{
					bits.used -= 31;
					if (bits.used == 0)
					{
						m2v->m_dctType = bits.current >> 31;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_dctType = (bits.next >> (1 - bits.used) | bits.current) >> 31;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}
			else
			{
				m2v->m_dctType = 0;
			}
			// quantiser_scale_code
			if ((m2v->m_macroblockType & kMbQuant) != 0)
			{
				if (bits.used + 5 < 32)
				{
					m2v->m_quantiserScaleCode = bits.current >> 27;
					bits.current <<= 5;
					bits.used += 5;
				}
				else
				{
					bits.used -= 27;
					if (bits.used == 0)
					{
						m2v->m_quantiserScaleCode = bits.current >> 27;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_quantiserScaleCode = (bits.next >> (5 - bits.used) | bits.current) >> 27;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				m2v->m_quantiserScale =
					g_mpvm2v_QuantiserScale[m2v->m_qScaleType][m2v->m_quantiserScaleCode];
			}
			// the motion vectors (forward also for intra macroblocks with concealment vectors), the
			// concealment vectors' marker bit
			const bool concealment = (m2v->m_macroblockType & kMbIntra) != 0 && m2v->m_concealmentVectors != 0;
			if ((m2v->m_macroblockType & kMbMotionForward) != 0 || concealment)
			{
				if (m2v->m_motionVectorCount == 1)
				{
					if (m2v->m_mvFormat == 1 && m2v->m_dmv != 1)
					{
						if (bits.used + 1 < 32)
						{
							m2v->m_fieldSelect[0] = bits.current >> 31;
							bits.current <<= 1;
							bits.used += 1;
						}
						else
						{
							bits.used -= 31;
							if (bits.used == 0)
							{
								m2v->m_fieldSelect[0] = bits.current >> 31;
								bits.current = bits.next;
							}
							else
							{
								m2v->m_fieldSelect[0] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
								bits.current = bits.next << bits.used;
							}
							MPV_READ32(bits.next, bits.data);
						}
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 0, 0, t);
					}
					m2v->m_pmv[4] = m2v->m_pmv[0];
					m2v->m_pmv[5] = m2v->m_pmv[1];
				}
				else
				{
					if (bits.used + 1 < 32)
					{
						m2v->m_fieldSelect[0] = bits.current >> 31;
						bits.current <<= 1;
						bits.used += 1;
					}
					else
					{
						bits.used -= 31;
						if (bits.used == 0)
						{
							m2v->m_fieldSelect[0] = bits.current >> 31;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_fieldSelect[0] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 0, 0, t);
					}
					if (bits.used + 1 < 32)
					{
						m2v->m_fieldSelect[2] = bits.current >> 31;
						bits.current <<= 1;
						bits.used += 1;
					}
					else
					{
						bits.used -= 31;
						if (bits.used == 0)
						{
							m2v->m_fieldSelect[2] = bits.current >> 31;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_fieldSelect[2] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = 4 + t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 1, 0, t);
					}
				}
			}
			if ((m2v->m_macroblockType & kMbMotionBackward) != 0)
			{
				if (m2v->m_motionVectorCount == 1)
				{
					if (m2v->m_mvFormat == 1 && m2v->m_dmv != 1)
					{
						if (bits.used + 1 < 32)
						{
							m2v->m_fieldSelect[1] = bits.current >> 31;
							bits.current <<= 1;
							bits.used += 1;
						}
						else
						{
							bits.used -= 31;
							if (bits.used == 0)
							{
								m2v->m_fieldSelect[1] = bits.current >> 31;
								bits.current = bits.next;
							}
							else
							{
								m2v->m_fieldSelect[1] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
								bits.current = bits.next << bits.used;
							}
							MPV_READ32(bits.next, bits.data);
						}
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = 2 + t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[2 + t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 0, 1, t);
					}
					m2v->m_pmv[6] = m2v->m_pmv[2];
					m2v->m_pmv[7] = m2v->m_pmv[3];
				}
				else
				{
					if (bits.used + 1 < 32)
					{
						m2v->m_fieldSelect[1] = bits.current >> 31;
						bits.current <<= 1;
						bits.used += 1;
					}
					else
					{
						bits.used -= 31;
						if (bits.used == 0)
						{
							m2v->m_fieldSelect[1] = bits.current >> 31;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_fieldSelect[1] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = 2 + t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[2 + t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 0, 1, t);
					}
					if (bits.used + 1 < 32)
					{
						m2v->m_fieldSelect[3] = bits.current >> 31;
						bits.current <<= 1;
						bits.used += 1;
					}
					else
					{
						bits.used -= 31;
						if (bits.used == 0)
						{
							m2v->m_fieldSelect[3] = bits.current >> 31;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_fieldSelect[3] = (bits.next >> (1 - bits.used) | bits.current) >> 31;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
					for (int t = 0; t < 2; ++t)
					{
						const unsigned int index = 6 + t;
						const M2vVlc& entry = g_mpvm2v_Tables.motionCode[(bits.used > 21 ? bits.current >> 21 | bits.next >> (53 - bits.used) : bits.current >> 21)];
						if (entry.value == kInvalidCode)
						{
							++m2v->m_errors;
						}
						else
						{
							bits.used += entry.length;
							if (bits.used < 32)
							{
								bits.current <<= entry.length;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
						m2v->m_motionCode[index] = entry.value;
						const int fCode = m2v->m_fCode[2 + t];
						if (fCode != 1 && m2v->m_motionCode[index] != 0)
						{
							if (bits.used + (fCode - 1) < 32)
							{
								m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
								bits.current <<= (fCode - 1);
								bits.used += (fCode - 1);
							}
							else
							{
								bits.used += (fCode - 1) - 32;
								if (bits.used == 0)
								{
									m2v->m_motionResidual[index] = bits.current >> (32 - (fCode - 1));
									bits.current = bits.next;
								}
								else
								{
									m2v->m_motionResidual[index] = (bits.next >> ((fCode - 1) - bits.used) | bits.current) >> (32 - (fCode - 1));
									bits.current = bits.next << bits.used;
								}
								MPV_READ32(bits.next, bits.data);
							}
						}
						if (m2v->m_dmv == 1)
						{
							const M2vVlc& entry = g_mpvm2v_Tables.dmvector[(bits.used > 30 ? bits.current >> 30 | bits.next >> (62 - bits.used) : bits.current >> 30)];
							if (entry.value == kInvalidCode)
							{
								++m2v->m_errors;
							}
							else
							{
								bits.used += entry.length;
								if (bits.used < 32)
								{
									bits.current <<= entry.length;
								}
								else
								{
									bits.used -= 32;
									bits.current = bits.next << bits.used;
									MPV_READ32(bits.next, bits.data);
								}
							}
							m2v->m_dmvector[t] = entry.value;
						}
						mpvm2v_DecodeMotionVector(m2v, 1, 1, t);
					}
				}
			}
			if ((m2v->m_macroblockType & kMbIntra) != 0 && m2v->m_concealmentVectors != 0)
			{
				if (bits.used + 1 < 32)
				{
					m2v->m_markerBit = bits.current >> 31;
					bits.current <<= 1;
					bits.used += 1;
				}
				else
				{
					bits.used -= 31;
					if (bits.used == 0)
					{
						m2v->m_markerBit = bits.current >> 31;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_markerBit = (bits.next >> (1 - bits.used) | bits.current) >> 31;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}
			// coded_block_pattern (an invalid one counted twice)
			if ((m2v->m_macroblockType & kMbPattern) != 0)
			{
				const M2vVlc& entry = g_mpvm2v_Tables.codedBlockPattern[(bits.used > 23 ? bits.current >> 23 | bits.next >> (55 - bits.used) : bits.current >> 23)];
				if (entry.value == kInvalidCode)
				{
					++m2v->m_errors;
				}
				else
				{
					bits.used += entry.length;
					if (bits.used < 32)
					{
						bits.current <<= entry.length;
					}
					else
					{
						bits.used -= 32;
						bits.current = bits.next << bits.used;
						MPV_READ32(bits.next, bits.data);
					}
				}
				m2v->m_codedBlockPattern = entry.value;
				if (m2v->m_codedBlockPattern == kInvalidCode)
				{
					++m2v->m_errors;
				}
			}
		}
		if (m2v->m_errors != 0)
		{
			return 0xFFFFFFFF;
		}
		mpvm2v_SetCodedBlocks(m2v);
		m2v->m_bits = bits;
		m2v->m_state = kStateBlocks;
		const int failed = (m2v->m_macroblockType & kMbIntra) != 0
			? m2v->m_decodeIntraBlocks(m2v)
			: m2v->m_decodeBlocks(m2v);
		if (failed == 0)
		{
			return 0;
		}
		++m2v->m_errors;
		return 0xFFFFFFFF;
	}

	// one slice: its header from the stream's chunk, then macroblocks until the next start code (23
	// zero bits), an error or an abort. With 0x800 bytes or less of the chunk left, the decoded part
	// goes back to the stream and a new chunk is taken.
	void mpvm2v_DecodeSlice(MpvM2v* m2v, SJ sj)
	{
		m2v->m_state = kStateSliceHeader;
		++m2v->m_sliceCounts[m2v->m_pictureType];
		m2v->m_sliceEnded = 0;
		if ((m2v->m_sliceIncomplete == 0 || m2v->m_sliceIncomplete == 1) && m2v->m_sliceBroken == 0)
		{
			resetDcDctPred(m2v);
			resetVector(m2v);
			SJCK* const chunk = &m2v->m_chunk;
			sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);

			// the slice header: the start code, the vertical position's extension (pictures over 2800
			// lines), priority_breakpoint (data partitioning), quantiser_scale_code, the slice
			// extension and extra information
			M2vBits bits;
			{
				const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
				const int skipped = static_cast<int>(chunk->data - word) * 8;
				bits.data = word;
				unsigned int first;
				MPV_READ32(first, bits.data);
				first <<= skipped;
				MPV_READ32(bits.next, bits.data);
				bits.used = skipped;
				if (bits.used < 32)
				{
					bits.current = first << 0;
				}
				else
				{
					bits.used -= 32;
					bits.current = bits.next << bits.used;
					MPV_READ32(bits.next, bits.data);
				}
			}
			if (bits.used + 32 < 32)
			{
				m2v->m_startCode = bits.current >> 0;
				bits.current <<= 32;
				bits.used += 32;
			}
			else
			{
				bits.used += 0;
				if (bits.used == 0)
				{
					m2v->m_startCode = bits.current >> 0;
					bits.current = bits.next;
				}
				else
				{
					m2v->m_startCode = (bits.next >> (32 - bits.used) | bits.current) >> 0;
					bits.current = bits.next << bits.used;
				}
				MPV_READ32(bits.next, bits.data);
			}
			if (m2v->m_verticalSize > 0xAF0)
			{
				if (bits.used + 3 < 32)
				{
					m2v->m_verticalPositionExtension = bits.current >> 29;
					bits.current <<= 3;
					bits.used += 3;
				}
				else
				{
					bits.used -= 29;
					if (bits.used == 0)
					{
						m2v->m_verticalPositionExtension = bits.current >> 29;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_verticalPositionExtension = (bits.next >> (3 - bits.used) | bits.current) >> 29;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}
			if (m2v->m_scalableExtension == 1 && m2v->m_scalableMode == 0)
			{
				if (bits.used + 7 < 32)
				{
					m2v->m_priorityBreakpoint = bits.current >> 25;
					bits.current <<= 7;
					bits.used += 7;
				}
				else
				{
					bits.used -= 25;
					if (bits.used == 0)
					{
						m2v->m_priorityBreakpoint = bits.current >> 25;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_priorityBreakpoint = (bits.next >> (7 - bits.used) | bits.current) >> 25;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
			}
			if (bits.used + 5 < 32)
			{
				m2v->m_quantiserScaleCode = bits.current >> 27;
				bits.current <<= 5;
				bits.used += 5;
			}
			else
			{
				bits.used -= 27;
				if (bits.used == 0)
				{
					m2v->m_quantiserScaleCode = bits.current >> 27;
					bits.current = bits.next;
				}
				else
				{
					m2v->m_quantiserScaleCode = (bits.next >> (5 - bits.used) | bits.current) >> 27;
					bits.current = bits.next << bits.used;
				}
				MPV_READ32(bits.next, bits.data);
			}
			m2v->m_quantiserScale =
				g_mpvm2v_QuantiserScale[m2v->m_qScaleType][m2v->m_quantiserScaleCode];
			if (static_cast<int>(bits.current) < 0)
			{
				if (bits.used + 1 < 32)
				{
					m2v->m_sliceExtensionFlag = bits.current >> 31;
					bits.current <<= 1;
					bits.used += 1;
				}
				else
				{
					bits.used -= 31;
					if (bits.used == 0)
					{
						m2v->m_sliceExtensionFlag = bits.current >> 31;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_sliceExtensionFlag = (bits.next >> (1 - bits.used) | bits.current) >> 31;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				if (bits.used + 1 < 32)
				{
					m2v->m_intraSlice = bits.current >> 31;
					bits.current <<= 1;
					bits.used += 1;
				}
				else
				{
					bits.used -= 31;
					if (bits.used == 0)
					{
						m2v->m_intraSlice = bits.current >> 31;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_intraSlice = (bits.next >> (1 - bits.used) | bits.current) >> 31;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				if (bits.used + 7 < 32)
				{
					m2v->m_sliceReserved = bits.current >> 25;
					bits.current <<= 7;
					bits.used += 7;
				}
				else
				{
					bits.used -= 25;
					if (bits.used == 0)
					{
						m2v->m_sliceReserved = bits.current >> 25;
						bits.current = bits.next;
					}
					else
					{
						m2v->m_sliceReserved = (bits.next >> (7 - bits.used) | bits.current) >> 25;
						bits.current = bits.next << bits.used;
					}
					MPV_READ32(bits.next, bits.data);
				}
				while (static_cast<int>(bits.current) < 0)
				{
					if (bits.used + 1 < 32)
					{
						m2v->m_extraBitSlice = bits.current >> 31;
						bits.current <<= 1;
						bits.used += 1;
					}
					else
					{
						bits.used -= 31;
						if (bits.used == 0)
						{
							m2v->m_extraBitSlice = bits.current >> 31;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_extraBitSlice = (bits.next >> (1 - bits.used) | bits.current) >> 31;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
					if (bits.used + 8 < 32)
					{
						m2v->m_extraInformationSlice = bits.current >> 24;
						bits.current <<= 8;
						bits.used += 8;
					}
					else
					{
						bits.used -= 24;
						if (bits.used == 0)
						{
							m2v->m_extraInformationSlice = bits.current >> 24;
							bits.current = bits.next;
						}
						else
						{
							m2v->m_extraInformationSlice = (bits.next >> (8 - bits.used) | bits.current) >> 24;
							bits.current = bits.next << bits.used;
						}
						MPV_READ32(bits.next, bits.data);
					}
				}
			}
			if (bits.used + 1 < 32)
			{
				m2v->m_extraBitSlice = bits.current >> 31;
				bits.current <<= 1;
				bits.used += 1;
			}
			else
			{
				bits.used -= 31;
				if (bits.used == 0)
				{
					m2v->m_extraBitSlice = bits.current >> 31;
					bits.current = bits.next;
				}
				else
				{
					m2v->m_extraBitSlice = (bits.next >> (1 - bits.used) | bits.current) >> 31;
					bits.current = bits.next << bits.used;
				}
				MPV_READ32(bits.next, bits.data);
			}

			// the slice's first address: the macroblock before its row
			const unsigned int position = m2v->m_startCode & 0xFF;
			m2v->m_sliceVerticalPosition = position;
			const int row = m2v->m_verticalSize <= 0xAF0
				? static_cast<int>(position) - 1
				: m2v->m_verticalPositionExtension * 0x80 - 1 + static_cast<int>(position);
			m2v->m_row = row;
			m2v->m_address = row * m2v->m_mbWidth - 1;
			if (m2v->m_mbWidth == 0 || m2v->m_mbHeight == 0 || m2v->m_address < m2v->m_mbHeight * m2v->m_mbWidth)
			{
				do
				{
					const int bitOffset = bits.used & 7;
					const int consumed = static_cast<int>(bits.data + ((bits.used - bitOffset + 7) >> 3) - chunk->data) - 8;
					if (chunk->len - consumed <= kChunkReserve)
					{
						{
							SJCK rest;
							SJ_SplitChunk(chunk, consumed, chunk, &rest);
							sj->vtbl->PutChunk(sj, 0, chunk);
							sj->vtbl->UngetChunk(sj, 1, &rest);
						}
						sj->vtbl->GetChunk(sj, 1, 0x7FFFFFFF, chunk);
						{
							const unsigned char* const word = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned int>(chunk->data) & ~3u);
							const int skipped = static_cast<int>(chunk->data - word) * 8;
							bits.data = word;
							unsigned int first;
							MPV_READ32(first, bits.data);
							first <<= skipped;
							MPV_READ32(bits.next, bits.data);
							bits.used = skipped + bitOffset;
							if (bits.used < 32)
							{
								bits.current = first << bitOffset;
							}
							else
							{
								bits.used -= 32;
								bits.current = bits.next << bits.used;
								MPV_READ32(bits.next, bits.data);
							}
						}
					}
					m2v->m_bits = bits;
					const unsigned int failed = mpvm2v_DecodeMacroblocks(m2v);
					if (failed == 0)
					{
						m2v->m_outputMacroblock(m2v);
						M2VMC_MacroBlock(m2v);
					}
					bits = m2v->m_bits;
					if (failed != 0 || m2v->m_aborted != 0)
					{
						break;
					}
				} while ((bits.used > 9 ? bits.current >> 9 | bits.next >> (41 - bits.used) : bits.current >> 9) != 0);

				// ended before the picture's last macroblock: the next slice continues it
				const int width = m2v->m_mbWidth;
				const int height = m2v->m_mbHeight;
				m2v->m_sliceIncomplete = width != 0 && height != 0 && m2v->m_address != height * width - 1 ? 1 : 0;
				m2v->m_sliceBroken = 0;
			}
			else
			{
				++m2v->m_errors;
			}
			{
				SJCK rest;
				SJ_SplitChunk(chunk, static_cast<int>(bits.data + ((bits.used + 7) >> 3) - chunk->data) - 8, chunk, &rest);
				sj->vtbl->PutChunk(sj, 0, chunk);
				sj->vtbl->UngetChunk(sj, 1, &rest);
			}
			if (m2v->m_sliceEnded == 0)
			{
				return;
			}
		}
		++m2v->m_errors;
	}
}  // extern "C"

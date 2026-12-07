// CRI DCT: the floating point (FSRI) inverse transform.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>
#include <xmmintrin.h>

// The doubles after mpv_vlc's DCT code tables (0x00A5E8B8: 0.3536, 0.4904) are the inverse transform's,
// folded into its init.
extern "C"
{
	void criDct_Init();
	void criDct_Transform(void* in, void* out);
	const char* criDct_InitVersion();

	unsigned int* g_mpvlib_QuantMatrix;                              // 0x00DF9098
	extern const unsigned int g_mpvlib_DefaultQuantMatrix[0x14] = {
		0x3FB504F3u, 0x3FB504F3u, 0x3FB504F3u, 0x3FB504F3u, 0x40273D75u, 0x40273D75u, 0x40273D75u, 0x40273D75u,
		0x3FB504F3u, 0x3FB504F3u, 0x3FB504F3u, 0x3FB504F3u, 0x3F8A8BD4u, 0x3F8A8BD4u, 0x3F8A8BD4u, 0x3F8A8BD4u,
		0x3F43EF15u, 0x3F43EF15u, 0x3F43EF15u, 0x3F43EF15u
	};            // 0x00A5E8F8
	const char* g_mpvlib_DctVersion;                                 // 0x00DF909C
	// the matrix's memory, aligned to 16 bytes at run time (read as four-float vectors with aligned loads, FsriTransform)
	unsigned char g_mpvlib_QuantMatrixStorage[0x60];                 // 0x00DF90A0
	double g_mpvlib_IdctScales[8][8];                                // 0x00DF9100
	__declspec(align(16)) float g_mpvlib_IdctBasis[0x40][0x40];                            // 0x00DF9300

	// each coefficient's scale is the product of its row's and its column's (the cosines of the DCT)
	void mpvlib_InitIdct()
	{
		static const double scales[8] =
		{
			0.35355339059327379,
			0.49039264020161522,
			0.46193976625564337,
			0.41573480615127262,
			0.35355339059327379,
			0.27778511650980109,
			0.19134171618254489,
			0.097545161008064138,
		};
		for (int row = 0; row < 8; ++row)
		{
			for (int column = 0; column < 8; ++column)
			{
				g_mpvlib_IdctScales[row][column] = scales[row] * scales[column];
			}
		}
	}

	void mpvsl_ClearState(MpvSliceState* table)
	{
		memset(table, 0, sizeof(MpvSliceState));
	}

	// the zigzag position of a coefficient (in EAX; it never exceeds 255)
	int seq2dctfsir(int coefficient)
	{
		const int column = coefficient % 8;
		const int row = coefficient / 8;
		const int index = row % 4 + (column + (row / 4) * 8) * 4;
		while (0xFF < static_cast<unsigned int>(index))
		{
		}
		return index;
	}

	// the zigzag positions of 64 coefficients
	void DCT_FsriInitScanTbl(const signed char* coefficients, unsigned char* positions)
	{
		for (int i = 0; i < 0x40; ++i)
		{
			positions[i] = static_cast<unsigned char>(seq2dctfsir(coefficients[i]));
		}
	}

	void initB0Tbl()
	{
		unsigned int* const matrix = reinterpret_cast<unsigned int*>(reinterpret_cast<unsigned int>(g_mpvlib_QuantMatrixStorage + 0xF) & 0xFFFFFFF0);
		g_mpvlib_QuantMatrix = matrix;
		memcpy(matrix, g_mpvlib_DefaultQuantMatrix, sizeof(g_mpvlib_DefaultQuantMatrix));
	}

	namespace
	{
		// One 8 point fast inverse transform, of four columns at once. The constants are the table's
		// first, second, fourth and fifth vectors.
		void FsriTransform(const float* in, int stride, __m128* out)
		{
			const float* const constants = reinterpret_cast<const float*>(g_mpvlib_QuantMatrix);
			const __m128 k0 = _mm_load_ps(constants);
			const __m128 k4 = _mm_load_ps(constants + 4);
			const __m128 kC = _mm_load_ps(constants + 0xC);
			const __m128 k10 = _mm_load_ps(constants + 0x10);

			const __m128 row0 = _mm_load_ps(in);
			const __m128 row1 = _mm_load_ps(in + stride);
			const __m128 row2 = _mm_load_ps(in + stride * 2);
			const __m128 row3 = _mm_load_ps(in + stride * 3);
			const __m128 row4 = _mm_load_ps(in + stride * 4);
			const __m128 row5 = _mm_load_ps(in + stride * 5);
			const __m128 row6 = _mm_load_ps(in + stride * 6);
			const __m128 row7 = _mm_load_ps(in + stride * 7);

			// the even part
			const __m128 sum26 = _mm_add_ps(row6, row2);
			const __m128 difference04 = _mm_sub_ps(row0, row4);
			const __m128 sum04 = _mm_add_ps(row4, row0);
			const __m128 rotated26 = _mm_sub_ps(_mm_mul_ps(_mm_sub_ps(row2, row6), k0), sum26);
			const __m128 even3 = _mm_sub_ps(sum04, sum26);
			const __m128 even0 = _mm_add_ps(sum26, sum04);
			const __m128 even2 = _mm_sub_ps(difference04, rotated26);
			const __m128 even1 = _mm_add_ps(rotated26, difference04);

			// the odd part
			const __m128 difference53 = _mm_sub_ps(row5, row3);
			const __m128 sum35 = _mm_add_ps(row3, row5);
			const __m128 difference17 = _mm_sub_ps(row1, row7);
			const __m128 sum17 = _mm_add_ps(row7, row1);
			const __m128 odd0 = _mm_add_ps(sum35, sum17);
			const __m128 shared = _mm_mul_ps(_mm_sub_ps(difference53, difference17), k10);
			const __m128 odd1 = _mm_sub_ps(_mm_sub_ps(_mm_mul_ps(difference17, kC), shared), odd0);
			const __m128 odd2 = _mm_sub_ps(_mm_mul_ps(_mm_sub_ps(sum17, sum35), k0), odd1);
			const __m128 odd3 = _mm_sub_ps(_mm_sub_ps(_mm_mul_ps(difference53, k4), shared), odd2);

			out[0] = _mm_add_ps(odd0, even0);
			out[1] = _mm_add_ps(odd1, even1);
			out[2] = _mm_add_ps(odd2, even2);
			out[3] = _mm_add_ps(odd3, even3);
			out[4] = _mm_sub_ps(even3, odd3);
			out[5] = _mm_sub_ps(even2, odd2);
			out[6] = _mm_sub_ps(even1, odd1);
			out[7] = _mm_sub_ps(even0, odd0);
		}
	}

	// The inverse transform of a block: the rows, turned into the scratch's columns, then the columns
	// into the block's rounded shorts. (MMX in the original, whose emms ends it.)
	void DCT_FsriTrans(const void* coefficients, short* block, float* scratch)
	{
		const float* in = static_cast<const float*>(coefficients);
		float* target = scratch;
		for (int half = 0; half < 2; ++half)
		{
			__m128 out[8];
			FsriTransform(in, 4, out);
			for (int i = 0; i < 8; ++i)
			{
				__m128 value = out[i];
				_mm_store_ss(target + i, value);
				value = _mm_shuffle_ps(value, value, 0xE5);
				_mm_store_ss(target + i + 8, value);
				value = _mm_shuffle_ps(value, value, 0xE6);
				_mm_store_ss(target + i + 0x10, value);
				value = _mm_shuffle_ps(value, value, 0xE7);
				_mm_store_ss(target + i + 0x18, value);
			}
			in += 0x20;
			target += 0x20;
		}
		const float* column = scratch;
		for (int half = 0; half < 2; ++half)
		{
			__m128 out[8];
			FsriTransform(column, 8, out);
			for (int i = 0; i < 8; ++i)
			{
				const __m64 low = _mm_cvtps_pi32(out[i]);
				const __m64 high = _mm_cvtps_pi32(_mm_shuffle_ps(out[i], out[i], 0xEE));
				*reinterpret_cast<__m64*>(block + i * 8) = _mm_packs_pi32(low, high);
			}
			column += 4;
			block += 4;
		}
		_mm_empty();
	}

	// The six blocks of a macroblock, those whose bit is set in the pattern (from the top bit): a block
	// with coefficients goes through the transform, one without is its rounded DC value everywhere.
	void mpvlib_TransformBlocks(MpvSliceState* slice, int pattern)
	{
		char* work = slice->m_work;
		short** blocks = slice->m_blockPointers;
		void* const buffer = slice->m_buffer;
		for (int i = 0; i < 6; ++i)
		{
			if (pattern < 0)
			{
				if (slice->m_blockCounts[i] != 0)
				{
					DCT_FsriTrans(work, *blocks, static_cast<float*>(buffer));
				}
				else
				{
					const float dc = *reinterpret_cast<const float*>(work);
					const short value = static_cast<short>(dc < 0.0f ? dc - 0.5 : dc + 0.5);
					const unsigned int fill = (static_cast<int>(value) << 16) | static_cast<unsigned short>(value);
					unsigned int* const row = reinterpret_cast<unsigned int*>(*blocks);
					for (int j = 0x1F; j >= 0; --j)
					{
						row[j] = fill;
					}
				}
			}
			pattern <<= 1;
			work += 0x100;
			++blocks;
		}
	}

	// the same when only the DC value of each block is wanted
	void mpvlib_TransformBlocksDcOnly(MpvSliceState* slice, int pattern)
	{
		const char* work = slice->m_work;
		short** blocks = slice->m_blockPointers;
		for (int i = 0; i < 6; ++i)
		{
			if (pattern < 0)
			{
				const float dc = *reinterpret_cast<const float*>(work);
				if (dc > 0.0f)
				{
					**blocks = static_cast<short>(dc + 0.5);
				}
				else if (dc < 0.0f)
				{
					**blocks = static_cast<short>(dc - 0.5);
				}
				else
				{
					**blocks = 0;
				}
			}
			work += 0x100;
			++blocks;
			pattern += pattern;
		}
	}

	// the scales, in the zigzag order of a 64-float table
	void mpvlib_FillZigzagFloats(float* table)
	{
		for (int i = 0; i < 0x40; ++i)
		{
			const float scale = static_cast<float>(g_mpvlib_IdctScales[0][i]);
			table[seq2dctfsir(i)] = scale;
		}
	}

	// The basis of the fast inverse transform: for each coefficient, by zigzag position, what it alone
	// transforms to.
	void mpvlib_InitVlc()
	{
		double coefficients[0x40];
		double result[0x40];
		memset(g_mpvlib_IdctBasis, 0, sizeof(g_mpvlib_IdctBasis));
		criDct_Init();
		for (int coefficient = 0; coefficient < 0x40; ++coefficient)
		{
			for (int i = 0; i < 0x40; ++i)
			{
				coefficients[i] = i == coefficient ? 1.0 / g_mpvlib_IdctScales[0][i] : 0.0;
			}
			criDct_Transform(coefficients, result);
			float* basis = g_mpvlib_IdctBasis[seq2dctfsir(coefficient)];
			for (int i = 0; i < 0x40; ++i)
			{
				basis[i] = static_cast<float>(result[i]);
			}
		}
	}

	void mpvlib_TransformAllBlocks(MpvSliceState* slice)
	{
		mpvlib_TransformBlocks(slice, -1);
	}

	void mpvlib_TransformCodedBlocks(MpvSliceState* slice)
	{
		mpvlib_TransformBlocks(slice, static_cast<int>(slice->m_pattern));
	}

	void mpvlib_TransformAllBlocksDcOnly(MpvSliceState* slice)
	{
		mpvlib_TransformBlocksDcOnly(slice, -1);
	}

	void mpvlib_TransformCodedBlocksDcOnly(MpvSliceState* slice)
	{
		mpvlib_TransformBlocksDcOnly(slice, static_cast<int>(slice->m_pattern));
	}

	void mpvlib_Init()
	{
		g_mpvlib_DctVersion = criDct_InitVersion();
		initB0Tbl();
		mpvlib_InitIdct();
		mpvlib_InitVlc();
	}
}  // extern "C"

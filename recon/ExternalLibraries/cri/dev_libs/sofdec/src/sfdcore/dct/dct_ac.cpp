// CRI DCT: the reference (double precision) transform.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <math.h>

extern "C"
{
	const char* g_criDct_InitialVersion;                             // 0x00E986A0
	double g_criDct_TransposedTable[8][8];                           // 0x00E986A8
	double g_criDct_Table[8][8];                                     // 0x00E988A8
	const char* g_criDct_Version;                                    // 0x00E98AA8
	const char* criDct_InitVersion();
}

extern "C"
{
	// the DCT's basis: each frequency's cosines at the eight sample positions, and the same transposed
	void criDct_Init()
	{
		g_criDct_InitialVersion = criDct_InitVersion();
		for (int frequency = 0; frequency < 8; ++frequency)
		{
			const double scale = frequency == 0 ? 0.35355339059327379 : 0.5;
			const double step = frequency * 0.39269908169872414;
			for (int position = 0; position < 8; ++position)
			{
				const double value = cos((position + 0.5) * step) * scale;
				g_criDct_Table[frequency][position] = value;
				g_criDct_TransposedTable[position][frequency] = value;
			}
		}
	}

	// the 8x8 transform: the rows through the table, then the columns of that through the table
	void criDct_TransformWith(void* in, void* out, void* table)
	{
		const double (* const input)[8] = static_cast<const double (*)[8]>(in);
		double (* const output)[8] = static_cast<double (*)[8]>(out);
		const double (* const basis)[8] = static_cast<const double (*)[8]>(table);
		double rows[8][8];
		for (int i = 0; i < 8; ++i)
		{
			for (int j = 0; j < 8; ++j)
			{
				double sum = 0.0;
				for (int k = 0; k < 8; ++k)
				{
					sum += basis[k][j] * input[i][k];
				}
				rows[i][j] = sum;
			}
		}
		for (int i = 0; i < 8; ++i)
		{
			for (int j = 0; j < 8; ++j)
			{
				double sum = 0.0;
				for (int k = 0; k < 8; ++k)
				{
					sum += basis[k][j] * rows[k][i];
				}
				output[j][i] = sum;
			}
		}
	}

	void criDct_Transform(void* in, void* out)
	{
		criDct_TransformWith(in, out, g_criDct_Table);
	}

	// the version string set (and left in EAX)
	const char* criDct_InitVersion()
	{
		g_criDct_Version = "\nCRI DCT/PCx86 Ver.2.034 Build:Mar 19 2009 16:02:04\n\0Append: MSC1400\n";
		return g_criDct_Version;
	}
}  // extern "C"

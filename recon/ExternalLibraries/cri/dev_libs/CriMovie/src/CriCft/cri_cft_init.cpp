// CRI's colour converter (cft): its conversion tables (RGB 555 / 565, ARGB 8888, YUV, the
// dither tables) and the processor checks (MMX, SSE, SSE2).
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>

extern "C"
{
	int g_cft_Sse2 = -1;                                                 // 0x00BBE9E8
	int g_cft_Sse = -1;                                                  // 0x00BBE9EC
	int g_cft_Mmx = -1;                                                  // 0x00BBE9F0
	int g_cft_Rgb555Y[0x100];                                       // 0x00CE7210
	int g_cft_Rgb555CrR[0x100];                                     // 0x00CE7610
	int g_cft_Rgb555CrG[0x100];                                     // 0x00CDD610
	int g_cft_Rgb555CbG[0x100];                                     // 0x00CDDA10
	int g_cft_Rgb555CbB[0x100];                                     // 0x00CE0E10
	unsigned int g_cft_Rgb555R[0x300];                              // 0x00CDCA10
	unsigned int g_cft_Rgb555G[0x300];                              // 0x00CE7A10
	unsigned int g_cft_Rgb555B[0x300];                              // 0x00CE8610
	unsigned int g_cft_Rgb555DitherR[4][0x300];                     // 0x00CE4210
	unsigned int g_cft_Rgb555DitherG[4][0x300];                     // 0x00CDDE10
	unsigned int g_cft_Rgb555DitherB[4][0x300];                     // 0x00CE1210
	int g_cft_Rgb565Y[0x100];                                       // 0x00CF3A10
	int g_cft_Rgb565CrR[0x100];                                     // 0x00CF3E10
	int g_cft_Rgb565CrG[0x100];                                     // 0x00CE9E10
	int g_cft_Rgb565CbG[0x100];                                     // 0x00CEA210
	int g_cft_Rgb565CbB[0x100];                                     // 0x00CED610
	unsigned int g_cft_Rgb565R[0x300];                              // 0x00CE9210
	unsigned int g_cft_Rgb565G[0x300];                              // 0x00CF4210
	unsigned int g_cft_Rgb565B[0x300];                              // 0x00CF4E10
	unsigned int g_cft_Rgb565DitherR[4][0x300];                     // 0x00CF0A10
	unsigned int g_cft_Rgb565DitherG[4][0x300];                     // 0x00CEA610
	unsigned int g_cft_Rgb565DitherB[4][0x300];                     // 0x00CEDA10
	int g_cft_Rgb565Ready;                                          // 0x00CF5A10
	int g_cft_ArgbY[0x100];                                         // 0x00CF6618
	int g_cft_ArgbCrR[0x100];                                       // 0x00CF5A18
	int g_cft_ArgbCrG[0x100];                                       // 0x00CF6218
	int g_cft_ArgbCbG[0x100];                                       // 0x00CF6A18
	int g_cft_ArgbCbB[0x100];                                       // 0x00CF5E18
	int g_cft_ArgbLow[0x100];                                       // 0x00CF6E18
	int g_cft_ArgbMid[0x100];                                       // 0x00CF7218
	int g_cft_ArgbHigh[0x100];                                      // 0x00CF7618
	short g_cft_GreenTable[0x100][0x100];                           // 0x00FBCE80
	int g_cft_RedTable[0x100][0x100];                               // 0x00EECE20
	unsigned char g_cft_BlueTable[0x100][0x100];                    // 0x00F2CE40
	unsigned short g_cft_GreenClip[0x100][0x400];                   // 0x00F3CE60
}

extern "C"
{
	// a channel's table: zero below, the value's top bits at their place in a 16-bit pixel (twice),
	// the largest above
	static void createBitcutClipTable32(unsigned int* table, int bits, int shift)
	{
		for (int i = 0; i < 0x100; ++i)
		{
			table[i] = 0;
		}
		for (unsigned int i = 0; i < 0x100; ++i)
		{
			const unsigned int value = (i >> (8 - bits)) << shift;
			table[0x100 + i] = value << 0x10 | value;
		}
		const int top = (0xFF >> (8 - bits)) << shift;
		for (int i = 0; i < 0x100; ++i)
		{
			table[0x200 + i] = top;
		}
	}

	// as createBitcutClipTable32, with the bits dropped rounded by a 2x2 ordered dither (the phase)
	static void createBitcut5GradPtnDitherClipTable32(unsigned int* table, int shift, int phase, int bits)
	{
		const int dropped = 8 - bits;
		const int pattern[4] = { 3, 1, 2, 4 };
		const int largest = (1 << bits) - 1;
		for (int i = 0; i < 0x100; ++i)
		{
			table[i] = 0;
		}
		unsigned int* at = table + 0x100;
		for (int i = 0; i < 0x100; ++i)
		{
			int value = i >> dropped;
			if (value != largest && static_cast<int>(pattern[phase] * (1 << dropped) / 5 + 0.5) < (((1 << dropped) - 1) & i))
			{
				++value;
			}
			const unsigned int v = static_cast<unsigned int>(value) << shift;
			*at = v << 0x10 | v;
			++at;
		}
		const int top = (0xFF >> dropped) << shift;
		for (int i = 0; i < 0x100; ++i)
		{
			table[0x200 + i] = top << 0x10 | top;
		}
	}

	void CFT_Ycc420plnToRgb555Init()
	{
		for (int i = 0; i < 0x100; ++i)
		{
			g_cft_Rgb555Y[i] = static_cast<int>(((i - 0x10) * 1.164 + 0.5 + 256.0) * 1048576.0);
		}
		for (int i = 0; i < 0x100; ++i)
		{
			const double c = i - 0x80;
			g_cft_Rgb555CrR[i] = static_cast<int>(c * 1.596 * 1048576.0);
			g_cft_Rgb555CrG[i] = static_cast<int>(c * 0.813 * 1048576.0);
			g_cft_Rgb555CbG[i] = static_cast<int>(c * 0.392 * 1048576.0);
			g_cft_Rgb555CbB[i] = static_cast<int>(c * 2.017 * 1048576.0);
		}
		createBitcutClipTable32(g_cft_Rgb555R, 5, 10);
		createBitcutClipTable32(g_cft_Rgb555G, 5, 5);
		createBitcutClipTable32(g_cft_Rgb555B, 5, 0);
		for (int phase = 0; phase < 4; ++phase)
		{
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb555DitherR[phase], 10, phase, 5);
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb555DitherG[phase], 5, phase, 5);
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb555DitherB[phase], 0, phase, 5);
		}
	}

	void CFT_Ycc420plnToRgb565Init()
	{
		for (int i = 0; i < 0x100; ++i)
		{
			g_cft_Rgb565Y[i] = static_cast<int>(((i - 0x10) * 1.164 + 0.5 + 256.0) * 1048576.0);
		}
		for (int i = 0; i < 0x100; ++i)
		{
			const double c = i - 0x80;
			g_cft_Rgb565CrR[i] = static_cast<int>(c * 1.596 * 1048576.0);
			g_cft_Rgb565CrG[i] = static_cast<int>(c * 0.813 * 1048576.0);
			g_cft_Rgb565CbG[i] = static_cast<int>(c * 0.392 * 1048576.0);
			g_cft_Rgb565CbB[i] = static_cast<int>(c * 2.017 * 1048576.0);
		}
		createBitcutClipTable32(g_cft_Rgb565R, 5, 11);
		createBitcutClipTable32(g_cft_Rgb565G, 6, 5);
		createBitcutClipTable32(g_cft_Rgb565B, 5, 0);
		for (int phase = 0; phase < 4; ++phase)
		{
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb565DitherR[phase], 11, phase, 5);
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb565DitherG[phase], 5, phase, 6);
			createBitcut5GradPtnDitherClipTable32(g_cft_Rgb565DitherB[phase], 0, phase, 5);
		}
		g_cft_Rgb565Ready = 1;
	}

	void CFT_Ycc420plnTo8888CombiInit()
	{
		for (int i = 0; i < 0x100; ++i)
		{
			g_cft_ArgbY[i] = static_cast<int>(((i - 0x10) * 1.164 + 0.5 + 256.0) * 1048576.0);
		}
		for (int i = 0; i < 0x100; ++i)
		{
			const double c = i - 0x80;
			g_cft_ArgbCrR[i] = static_cast<int>(c * 1.596 * 1048576.0);
			g_cft_ArgbCrG[i] = static_cast<int>(c * 0.813 * 1048576.0);
			g_cft_ArgbCbG[i] = static_cast<int>(c * 0.392 * 1048576.0);
			g_cft_ArgbCbB[i] = static_cast<int>(c * 2.017 * 1048576.0);
		}
		for (int i = 0; i < 0x100; ++i)
		{
			g_cft_ArgbLow[i] = 0;
			g_cft_ArgbMid[i] = i;
			g_cft_ArgbHigh[i] = 0xFF;
		}
	}

	// nothing to set up in this version (the table converter only)
	void CFT_Ycc420plnToArgb8888Init()
	{
	}

	// nothing to set up in this version
	void CFT_Ycc420plnToArgb8888PrgInit()
	{
	}

	// the YUV direct tables: green by (Cb, Cr), red and blue by (Y, Cr / Cb), green clipped by Y
	void CFT_Ycc420plnToArgb8888IntInit()
	{
		for (int cb = 0; cb < 0x100; ++cb)
		{
			const double b = (cb - 0x80) * 0.392;
			for (int cr = 0; cr < 0x100; ++cr)
			{
				const double r = (cr - 0x80) * 0.813;
				g_cft_GreenTable[cb][cr] = static_cast<short>(static_cast<int>(floor(r + r + (b + b) + 0.5)) + 0x134);
			}
		}
		const double zero = 0.0;
		for (int y = 0; y < 0x100; ++y)
		{
			const double luma = (y - 0x10) * 1.164;
			for (int c = 0; c < 0x100; ++c)
			{
				const int offset = c - 0x80;
				double red = offset * 1.596 + luma;
				red = red < zero ? zero : red > 255.0 ? 255.0 : red + 0.5;
				g_cft_RedTable[y][c] = static_cast<unsigned char>(static_cast<int>(red)) << 0x10;
				double blue = offset * 2.017 + luma;
				blue = blue < zero ? zero : blue > 255.0 ? 255.0 : blue + 0.5;
				g_cft_BlueTable[y][c] = static_cast<unsigned char>(static_cast<int>(blue));
			}
			for (int g = 0; g < 0x400; ++g)
			{
				double green = ((luma + luma) - (g - 0x134)) * 0.5;
				green = green < zero ? zero : green > 255.0 ? 255.0 : green + 0.5;
				g_cft_GreenClip[y][g] = static_cast<unsigned short>(static_cast<unsigned char>(static_cast<int>(green)) << 8);
			}
		}
	}

	// the processor's support for SSE2, SSE and MMX, found once by trying an instruction of each
	int cft_IsSse2()
	{
		if (g_cft_Sse2 == -1)
		{
			g_cft_Sse2 = 0;
			__try
			{
				__asm paddq xmm1, xmm2
				g_cft_Sse2 = 1;
			}
			__except (1)
			{
				g_cft_Sse2 = 0;
			}
		}
		return g_cft_Sse2;
	}

	int cft_IsSse()
	{
		if (g_cft_Sse == -1)
		{
			g_cft_Sse = 0;
			__try
			{
				__asm orps xmm1, xmm2
				g_cft_Sse = 1;
			}
			__except (1)
			{
				g_cft_Sse = 0;
			}
		}
		return g_cft_Sse;
	}

	int cft_IsMmx()
	{
		if (g_cft_Mmx == -1)
		{
			g_cft_Mmx = 0;
			__try
			{
				__asm emms
				g_cft_Mmx = 1;
			}
			__except (1)
			{
				g_cft_Mmx = 0;
			}
		}
		return g_cft_Mmx;
	}
}  // extern "C"

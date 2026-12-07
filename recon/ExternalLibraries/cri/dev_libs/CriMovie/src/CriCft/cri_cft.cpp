// CRI's colour converter (cft): the version string, function names and the YCbCr 4:2:0 to ARGB
// 8888 conversion through a user table, with MMX and SSE versions, and the alpha copies.
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>

// a user colour table: per luma, Cb and Cr value the four shorts (scaled by 64) added for a pixel
struct CriCftTable
{
	__m64 m_luma[0x100];                // +0x0000
	__m64 m_blue[0x100];                // +0x0800
	__m64 m_red[0x100];                 // +0x1000
};
static_assert(sizeof(CriCftTable) == 0x1800, "layout of CriCftTable");

// the converters' view of a picture: its three plane addresses, then their pitches
struct CriCftYccPlanes
{
	const unsigned char* m_plane[3];    // Y, Cb, Cr
	int m_pitch[3];
};

// a table entry: four shorts (blue, green, red, alpha terms, scaled by 64)
#define CFT_ENTRY(c0, c1, c2, c3) { static_cast<unsigned __int64>(static_cast<unsigned short>(c0)) | static_cast<unsigned __int64>(static_cast<unsigned short>(c1)) << 16 | static_cast<unsigned __int64>(static_cast<unsigned short>(c2)) << 32 | static_cast<unsigned __int64>(static_cast<unsigned short>(c3)) << 48 }

extern "C"
{
	// the table used when the caller gives none (ITU-R BT.601, opaque alpha)
	CriCftTable g_cft_DefaultTable =
	{
		{   // m_luma
			CFT_ENTRY(-1160, -1160, -1160, 16320), CFT_ENTRY(-1085, -1085, -1085, 16320),
			CFT_ENTRY(-1011, -1011, -1011, 16320), CFT_ENTRY(-936, -936, -936, 16320),
			CFT_ENTRY(-862, -862, -862, 16320), CFT_ENTRY(-787, -787, -787, 16320),
			CFT_ENTRY(-713, -713, -713, 16320), CFT_ENTRY(-638, -638, -638, 16320),
			CFT_ENTRY(-564, -564, -564, 16320), CFT_ENTRY(-489, -489, -489, 16320),
			CFT_ENTRY(-415, -415, -415, 16320), CFT_ENTRY(-340, -340, -340, 16320),
			CFT_ENTRY(-266, -266, -266, 16320), CFT_ENTRY(-191, -191, -191, 16320),
			CFT_ENTRY(-117, -117, -117, 16320), CFT_ENTRY(-42, -42, -42, 16320),
			CFT_ENTRY(32, 32, 32, 16320), CFT_ENTRY(106, 106, 106, 16320),
			CFT_ENTRY(181, 181, 181, 16320), CFT_ENTRY(255, 255, 255, 16320),
			CFT_ENTRY(330, 330, 330, 16320), CFT_ENTRY(404, 404, 404, 16320),
			CFT_ENTRY(479, 479, 479, 16320), CFT_ENTRY(553, 553, 553, 16320),
			CFT_ENTRY(628, 628, 628, 16320), CFT_ENTRY(702, 702, 702, 16320),
			CFT_ENTRY(777, 777, 777, 16320), CFT_ENTRY(851, 851, 851, 16320),
			CFT_ENTRY(926, 926, 926, 16320), CFT_ENTRY(1000, 1000, 1000, 16320),
			CFT_ENTRY(1075, 1075, 1075, 16320), CFT_ENTRY(1149, 1149, 1149, 16320),
			CFT_ENTRY(1224, 1224, 1224, 16320), CFT_ENTRY(1298, 1298, 1298, 16320),
			CFT_ENTRY(1373, 1373, 1373, 16320), CFT_ENTRY(1447, 1447, 1447, 16320),
			CFT_ENTRY(1522, 1522, 1522, 16320), CFT_ENTRY(1596, 1596, 1596, 16320),
			CFT_ENTRY(1671, 1671, 1671, 16320), CFT_ENTRY(1745, 1745, 1745, 16320),
			CFT_ENTRY(1820, 1820, 1820, 16320), CFT_ENTRY(1894, 1894, 1894, 16320),
			CFT_ENTRY(1969, 1969, 1969, 16320), CFT_ENTRY(2043, 2043, 2043, 16320),
			CFT_ENTRY(2118, 2118, 2118, 16320), CFT_ENTRY(2192, 2192, 2192, 16320),
			CFT_ENTRY(2267, 2267, 2267, 16320), CFT_ENTRY(2341, 2341, 2341, 16320),
			CFT_ENTRY(2416, 2416, 2416, 16320), CFT_ENTRY(2490, 2490, 2490, 16320),
			CFT_ENTRY(2565, 2565, 2565, 16320), CFT_ENTRY(2639, 2639, 2639, 16320),
			CFT_ENTRY(2714, 2714, 2714, 16320), CFT_ENTRY(2788, 2788, 2788, 16320),
			CFT_ENTRY(2863, 2863, 2863, 16320), CFT_ENTRY(2937, 2937, 2937, 16320),
			CFT_ENTRY(3012, 3012, 3012, 16320), CFT_ENTRY(3086, 3086, 3086, 16320),
			CFT_ENTRY(3161, 3161, 3161, 16320), CFT_ENTRY(3235, 3235, 3235, 16320),
			CFT_ENTRY(3310, 3310, 3310, 16320), CFT_ENTRY(3384, 3384, 3384, 16320),
			CFT_ENTRY(3459, 3459, 3459, 16320), CFT_ENTRY(3533, 3533, 3533, 16320),
			CFT_ENTRY(3608, 3608, 3608, 16320), CFT_ENTRY(3682, 3682, 3682, 16320),
			CFT_ENTRY(3757, 3757, 3757, 16320), CFT_ENTRY(3831, 3831, 3831, 16320),
			CFT_ENTRY(3906, 3906, 3906, 16320), CFT_ENTRY(3980, 3980, 3980, 16320),
			CFT_ENTRY(4055, 4055, 4055, 16320), CFT_ENTRY(4129, 4129, 4129, 16320),
			CFT_ENTRY(4204, 4204, 4204, 16320), CFT_ENTRY(4278, 4278, 4278, 16320),
			CFT_ENTRY(4353, 4353, 4353, 16320), CFT_ENTRY(4427, 4427, 4427, 16320),
			CFT_ENTRY(4502, 4502, 4502, 16320), CFT_ENTRY(4576, 4576, 4576, 16320),
			CFT_ENTRY(4651, 4651, 4651, 16320), CFT_ENTRY(4725, 4725, 4725, 16320),
			CFT_ENTRY(4800, 4800, 4800, 16320), CFT_ENTRY(4874, 4874, 4874, 16320),
			CFT_ENTRY(4949, 4949, 4949, 16320), CFT_ENTRY(5023, 5023, 5023, 16320),
			CFT_ENTRY(5098, 5098, 5098, 16320), CFT_ENTRY(5172, 5172, 5172, 16320),
			CFT_ENTRY(5247, 5247, 5247, 16320), CFT_ENTRY(5321, 5321, 5321, 16320),
			CFT_ENTRY(5396, 5396, 5396, 16320), CFT_ENTRY(5470, 5470, 5470, 16320),
			CFT_ENTRY(5545, 5545, 5545, 16320), CFT_ENTRY(5619, 5619, 5619, 16320),
			CFT_ENTRY(5694, 5694, 5694, 16320), CFT_ENTRY(5768, 5768, 5768, 16320),
			CFT_ENTRY(5843, 5843, 5843, 16320), CFT_ENTRY(5917, 5917, 5917, 16320),
			CFT_ENTRY(5992, 5992, 5992, 16320), CFT_ENTRY(6066, 6066, 6066, 16320),
			CFT_ENTRY(6141, 6141, 6141, 16320), CFT_ENTRY(6215, 6215, 6215, 16320),
			CFT_ENTRY(6290, 6290, 6290, 16320), CFT_ENTRY(6364, 6364, 6364, 16320),
			CFT_ENTRY(6439, 6439, 6439, 16320), CFT_ENTRY(6513, 6513, 6513, 16320),
			CFT_ENTRY(6588, 6588, 6588, 16320), CFT_ENTRY(6662, 6662, 6662, 16320),
			CFT_ENTRY(6737, 6737, 6737, 16320), CFT_ENTRY(6811, 6811, 6811, 16320),
			CFT_ENTRY(6886, 6886, 6886, 16320), CFT_ENTRY(6960, 6960, 6960, 16320),
			CFT_ENTRY(7035, 7035, 7035, 16320), CFT_ENTRY(7109, 7109, 7109, 16320),
			CFT_ENTRY(7184, 7184, 7184, 16320), CFT_ENTRY(7258, 7258, 7258, 16320),
			CFT_ENTRY(7333, 7333, 7333, 16320), CFT_ENTRY(7407, 7407, 7407, 16320),
			CFT_ENTRY(7482, 7482, 7482, 16320), CFT_ENTRY(7556, 7556, 7556, 16320),
			CFT_ENTRY(7631, 7631, 7631, 16320), CFT_ENTRY(7705, 7705, 7705, 16320),
			CFT_ENTRY(7780, 7780, 7780, 16320), CFT_ENTRY(7854, 7854, 7854, 16320),
			CFT_ENTRY(7929, 7929, 7929, 16320), CFT_ENTRY(8003, 8003, 8003, 16320),
			CFT_ENTRY(8078, 8078, 8078, 16320), CFT_ENTRY(8152, 8152, 8152, 16320),
			CFT_ENTRY(8227, 8227, 8227, 16320), CFT_ENTRY(8301, 8301, 8301, 16320),
			CFT_ENTRY(8376, 8376, 8376, 16320), CFT_ENTRY(8450, 8450, 8450, 16320),
			CFT_ENTRY(8525, 8525, 8525, 16320), CFT_ENTRY(8599, 8599, 8599, 16320),
			CFT_ENTRY(8674, 8674, 8674, 16320), CFT_ENTRY(8748, 8748, 8748, 16320),
			CFT_ENTRY(8823, 8823, 8823, 16320), CFT_ENTRY(8897, 8897, 8897, 16320),
			CFT_ENTRY(8972, 8972, 8972, 16320), CFT_ENTRY(9046, 9046, 9046, 16320),
			CFT_ENTRY(9121, 9121, 9121, 16320), CFT_ENTRY(9195, 9195, 9195, 16320),
			CFT_ENTRY(9270, 9270, 9270, 16320), CFT_ENTRY(9344, 9344, 9344, 16320),
			CFT_ENTRY(9418, 9418, 9418, 16320), CFT_ENTRY(9493, 9493, 9493, 16320),
			CFT_ENTRY(9567, 9567, 9567, 16320), CFT_ENTRY(9642, 9642, 9642, 16320),
			CFT_ENTRY(9716, 9716, 9716, 16320), CFT_ENTRY(9791, 9791, 9791, 16320),
			CFT_ENTRY(9865, 9865, 9865, 16320), CFT_ENTRY(9940, 9940, 9940, 16320),
			CFT_ENTRY(10014, 10014, 10014, 16320), CFT_ENTRY(10089, 10089, 10089, 16320),
			CFT_ENTRY(10163, 10163, 10163, 16320), CFT_ENTRY(10238, 10238, 10238, 16320),
			CFT_ENTRY(10312, 10312, 10312, 16320), CFT_ENTRY(10387, 10387, 10387, 16320),
			CFT_ENTRY(10461, 10461, 10461, 16320), CFT_ENTRY(10536, 10536, 10536, 16320),
			CFT_ENTRY(10610, 10610, 10610, 16320), CFT_ENTRY(10685, 10685, 10685, 16320),
			CFT_ENTRY(10759, 10759, 10759, 16320), CFT_ENTRY(10834, 10834, 10834, 16320),
			CFT_ENTRY(10908, 10908, 10908, 16320), CFT_ENTRY(10983, 10983, 10983, 16320),
			CFT_ENTRY(11057, 11057, 11057, 16320), CFT_ENTRY(11132, 11132, 11132, 16320),
			CFT_ENTRY(11206, 11206, 11206, 16320), CFT_ENTRY(11281, 11281, 11281, 16320),
			CFT_ENTRY(11355, 11355, 11355, 16320), CFT_ENTRY(11430, 11430, 11430, 16320),
			CFT_ENTRY(11504, 11504, 11504, 16320), CFT_ENTRY(11579, 11579, 11579, 16320),
			CFT_ENTRY(11653, 11653, 11653, 16320), CFT_ENTRY(11728, 11728, 11728, 16320),
			CFT_ENTRY(11802, 11802, 11802, 16320), CFT_ENTRY(11877, 11877, 11877, 16320),
			CFT_ENTRY(11951, 11951, 11951, 16320), CFT_ENTRY(12026, 12026, 12026, 16320),
			CFT_ENTRY(12100, 12100, 12100, 16320), CFT_ENTRY(12175, 12175, 12175, 16320),
			CFT_ENTRY(12249, 12249, 12249, 16320), CFT_ENTRY(12324, 12324, 12324, 16320),
			CFT_ENTRY(12398, 12398, 12398, 16320), CFT_ENTRY(12473, 12473, 12473, 16320),
			CFT_ENTRY(12547, 12547, 12547, 16320), CFT_ENTRY(12622, 12622, 12622, 16320),
			CFT_ENTRY(12696, 12696, 12696, 16320), CFT_ENTRY(12771, 12771, 12771, 16320),
			CFT_ENTRY(12845, 12845, 12845, 16320), CFT_ENTRY(12920, 12920, 12920, 16320),
			CFT_ENTRY(12994, 12994, 12994, 16320), CFT_ENTRY(13069, 13069, 13069, 16320),
			CFT_ENTRY(13143, 13143, 13143, 16320), CFT_ENTRY(13218, 13218, 13218, 16320),
			CFT_ENTRY(13292, 13292, 13292, 16320), CFT_ENTRY(13367, 13367, 13367, 16320),
			CFT_ENTRY(13441, 13441, 13441, 16320), CFT_ENTRY(13516, 13516, 13516, 16320),
			CFT_ENTRY(13590, 13590, 13590, 16320), CFT_ENTRY(13665, 13665, 13665, 16320),
			CFT_ENTRY(13739, 13739, 13739, 16320), CFT_ENTRY(13814, 13814, 13814, 16320),
			CFT_ENTRY(13888, 13888, 13888, 16320), CFT_ENTRY(13963, 13963, 13963, 16320),
			CFT_ENTRY(14037, 14037, 14037, 16320), CFT_ENTRY(14112, 14112, 14112, 16320),
			CFT_ENTRY(14186, 14186, 14186, 16320), CFT_ENTRY(14261, 14261, 14261, 16320),
			CFT_ENTRY(14335, 14335, 14335, 16320), CFT_ENTRY(14410, 14410, 14410, 16320),
			CFT_ENTRY(14484, 14484, 14484, 16320), CFT_ENTRY(14559, 14559, 14559, 16320),
			CFT_ENTRY(14633, 14633, 14633, 16320), CFT_ENTRY(14708, 14708, 14708, 16320),
			CFT_ENTRY(14782, 14782, 14782, 16320), CFT_ENTRY(14857, 14857, 14857, 16320),
			CFT_ENTRY(14931, 14931, 14931, 16320), CFT_ENTRY(15006, 15006, 15006, 16320),
			CFT_ENTRY(15080, 15080, 15080, 16320), CFT_ENTRY(15155, 15155, 15155, 16320),
			CFT_ENTRY(15229, 15229, 15229, 16320), CFT_ENTRY(15304, 15304, 15304, 16320),
			CFT_ENTRY(15378, 15378, 15378, 16320), CFT_ENTRY(15453, 15453, 15453, 16320),
			CFT_ENTRY(15527, 15527, 15527, 16320), CFT_ENTRY(15602, 15602, 15602, 16320),
			CFT_ENTRY(15676, 15676, 15676, 16320), CFT_ENTRY(15751, 15751, 15751, 16320),
			CFT_ENTRY(15825, 15825, 15825, 16320), CFT_ENTRY(15900, 15900, 15900, 16320),
			CFT_ENTRY(15974, 15974, 15974, 16320), CFT_ENTRY(16049, 16049, 16049, 16320),
			CFT_ENTRY(16123, 16123, 16123, 16320), CFT_ENTRY(16198, 16198, 16198, 16320),
			CFT_ENTRY(16272, 16272, 16272, 16320), CFT_ENTRY(16347, 16347, 16347, 16320),
			CFT_ENTRY(16421, 16421, 16421, 16320), CFT_ENTRY(16496, 16496, 16496, 16320),
			CFT_ENTRY(16570, 16570, 16570, 16320), CFT_ENTRY(16645, 16645, 16645, 16320),
			CFT_ENTRY(16719, 16719, 16719, 16320), CFT_ENTRY(16794, 16794, 16794, 16320),
			CFT_ENTRY(16868, 16868, 16868, 16320), CFT_ENTRY(16943, 16943, 16943, 16320),
			CFT_ENTRY(17017, 17017, 17017, 16320), CFT_ENTRY(17092, 17092, 17092, 16320),
			CFT_ENTRY(17166, 17166, 17166, 16320), CFT_ENTRY(17241, 17241, 17241, 16320),
			CFT_ENTRY(17315, 17315, 17315, 16320), CFT_ENTRY(17390, 17390, 17390, 16320),
			CFT_ENTRY(17464, 17464, 17464, 16320), CFT_ENTRY(17539, 17539, 17539, 16320),
			CFT_ENTRY(17613, 17613, 17613, 16320), CFT_ENTRY(17688, 17688, 17688, 16320),
			CFT_ENTRY(17762, 17762, 17762, 16320), CFT_ENTRY(17837, 17837, 17837, 16320)
		},
		{   // m_blue
			CFT_ENTRY(-16523, 3211, 0, 0), CFT_ENTRY(-16394, 3186, 0, 0),
			CFT_ENTRY(-16265, 3161, 0, 0), CFT_ENTRY(-16136, 3136, 0, 0),
			CFT_ENTRY(-16007, 3111, 0, 0), CFT_ENTRY(-15878, 3086, 0, 0),
			CFT_ENTRY(-15749, 3061, 0, 0), CFT_ENTRY(-15620, 3036, 0, 0),
			CFT_ENTRY(-15491, 3011, 0, 0), CFT_ENTRY(-15361, 2985, 0, 0),
			CFT_ENTRY(-15232, 2960, 0, 0), CFT_ENTRY(-15103, 2935, 0, 0),
			CFT_ENTRY(-14974, 2910, 0, 0), CFT_ENTRY(-14845, 2885, 0, 0),
			CFT_ENTRY(-14716, 2860, 0, 0), CFT_ENTRY(-14587, 2835, 0, 0),
			CFT_ENTRY(-14458, 2810, 0, 0), CFT_ENTRY(-14329, 2785, 0, 0),
			CFT_ENTRY(-14200, 2760, 0, 0), CFT_ENTRY(-14071, 2735, 0, 0),
			CFT_ENTRY(-13942, 2710, 0, 0), CFT_ENTRY(-13812, 2684, 0, 0),
			CFT_ENTRY(-13683, 2659, 0, 0), CFT_ENTRY(-13554, 2634, 0, 0),
			CFT_ENTRY(-13425, 2609, 0, 0), CFT_ENTRY(-13296, 2584, 0, 0),
			CFT_ENTRY(-13167, 2559, 0, 0), CFT_ENTRY(-13038, 2534, 0, 0),
			CFT_ENTRY(-12909, 2509, 0, 0), CFT_ENTRY(-12780, 2484, 0, 0),
			CFT_ENTRY(-12651, 2459, 0, 0), CFT_ENTRY(-12522, 2434, 0, 0),
			CFT_ENTRY(-12392, 2408, 0, 0), CFT_ENTRY(-12263, 2383, 0, 0),
			CFT_ENTRY(-12134, 2358, 0, 0), CFT_ENTRY(-12005, 2333, 0, 0),
			CFT_ENTRY(-11876, 2308, 0, 0), CFT_ENTRY(-11747, 2283, 0, 0),
			CFT_ENTRY(-11618, 2258, 0, 0), CFT_ENTRY(-11489, 2233, 0, 0),
			CFT_ENTRY(-11360, 2208, 0, 0), CFT_ENTRY(-11231, 2183, 0, 0),
			CFT_ENTRY(-11102, 2158, 0, 0), CFT_ENTRY(-10972, 2132, 0, 0),
			CFT_ENTRY(-10843, 2107, 0, 0), CFT_ENTRY(-10714, 2082, 0, 0),
			CFT_ENTRY(-10585, 2057, 0, 0), CFT_ENTRY(-10456, 2032, 0, 0),
			CFT_ENTRY(-10327, 2007, 0, 0), CFT_ENTRY(-10198, 1982, 0, 0),
			CFT_ENTRY(-10069, 1957, 0, 0), CFT_ENTRY(-9940, 1932, 0, 0),
			CFT_ENTRY(-9811, 1907, 0, 0), CFT_ENTRY(-9682, 1882, 0, 0),
			CFT_ENTRY(-9553, 1857, 0, 0), CFT_ENTRY(-9423, 1831, 0, 0),
			CFT_ENTRY(-9294, 1806, 0, 0), CFT_ENTRY(-9165, 1781, 0, 0),
			CFT_ENTRY(-9036, 1756, 0, 0), CFT_ENTRY(-8907, 1731, 0, 0),
			CFT_ENTRY(-8778, 1706, 0, 0), CFT_ENTRY(-8649, 1681, 0, 0),
			CFT_ENTRY(-8520, 1656, 0, 0), CFT_ENTRY(-8391, 1631, 0, 0),
			CFT_ENTRY(-8262, 1606, 0, 0), CFT_ENTRY(-8133, 1581, 0, 0),
			CFT_ENTRY(-8003, 1555, 0, 0), CFT_ENTRY(-7874, 1530, 0, 0),
			CFT_ENTRY(-7745, 1505, 0, 0), CFT_ENTRY(-7616, 1480, 0, 0),
			CFT_ENTRY(-7487, 1455, 0, 0), CFT_ENTRY(-7358, 1430, 0, 0),
			CFT_ENTRY(-7229, 1405, 0, 0), CFT_ENTRY(-7100, 1380, 0, 0),
			CFT_ENTRY(-6971, 1355, 0, 0), CFT_ENTRY(-6842, 1330, 0, 0),
			CFT_ENTRY(-6713, 1305, 0, 0), CFT_ENTRY(-6583, 1279, 0, 0),
			CFT_ENTRY(-6454, 1254, 0, 0), CFT_ENTRY(-6325, 1229, 0, 0),
			CFT_ENTRY(-6196, 1204, 0, 0), CFT_ENTRY(-6067, 1179, 0, 0),
			CFT_ENTRY(-5938, 1154, 0, 0), CFT_ENTRY(-5809, 1129, 0, 0),
			CFT_ENTRY(-5680, 1104, 0, 0), CFT_ENTRY(-5551, 1079, 0, 0),
			CFT_ENTRY(-5422, 1054, 0, 0), CFT_ENTRY(-5293, 1029, 0, 0),
			CFT_ENTRY(-5164, 1004, 0, 0), CFT_ENTRY(-5034, 978, 0, 0),
			CFT_ENTRY(-4905, 953, 0, 0), CFT_ENTRY(-4776, 928, 0, 0),
			CFT_ENTRY(-4647, 903, 0, 0), CFT_ENTRY(-4518, 878, 0, 0),
			CFT_ENTRY(-4389, 853, 0, 0), CFT_ENTRY(-4260, 828, 0, 0),
			CFT_ENTRY(-4131, 803, 0, 0), CFT_ENTRY(-4002, 778, 0, 0),
			CFT_ENTRY(-3873, 753, 0, 0), CFT_ENTRY(-3744, 728, 0, 0),
			CFT_ENTRY(-3614, 702, 0, 0), CFT_ENTRY(-3485, 677, 0, 0),
			CFT_ENTRY(-3356, 652, 0, 0), CFT_ENTRY(-3227, 627, 0, 0),
			CFT_ENTRY(-3098, 602, 0, 0), CFT_ENTRY(-2969, 577, 0, 0),
			CFT_ENTRY(-2840, 552, 0, 0), CFT_ENTRY(-2711, 527, 0, 0),
			CFT_ENTRY(-2582, 502, 0, 0), CFT_ENTRY(-2453, 477, 0, 0),
			CFT_ENTRY(-2324, 452, 0, 0), CFT_ENTRY(-2194, 426, 0, 0),
			CFT_ENTRY(-2065, 401, 0, 0), CFT_ENTRY(-1936, 376, 0, 0),
			CFT_ENTRY(-1807, 351, 0, 0), CFT_ENTRY(-1678, 326, 0, 0),
			CFT_ENTRY(-1549, 301, 0, 0), CFT_ENTRY(-1420, 276, 0, 0),
			CFT_ENTRY(-1291, 251, 0, 0), CFT_ENTRY(-1162, 226, 0, 0),
			CFT_ENTRY(-1033, 201, 0, 0), CFT_ENTRY(-904, 176, 0, 0),
			CFT_ENTRY(-775, 151, 0, 0), CFT_ENTRY(-645, 125, 0, 0),
			CFT_ENTRY(-516, 100, 0, 0), CFT_ENTRY(-387, 75, 0, 0),
			CFT_ENTRY(-258, 50, 0, 0), CFT_ENTRY(-129, 25, 0, 0),
			CFT_ENTRY(0, 0, 0, 0), CFT_ENTRY(129, -25, 0, 0),
			CFT_ENTRY(258, -50, 0, 0), CFT_ENTRY(387, -75, 0, 0),
			CFT_ENTRY(516, -100, 0, 0), CFT_ENTRY(645, -125, 0, 0),
			CFT_ENTRY(775, -151, 0, 0), CFT_ENTRY(904, -176, 0, 0),
			CFT_ENTRY(1033, -201, 0, 0), CFT_ENTRY(1162, -226, 0, 0),
			CFT_ENTRY(1291, -251, 0, 0), CFT_ENTRY(1420, -276, 0, 0),
			CFT_ENTRY(1549, -301, 0, 0), CFT_ENTRY(1678, -326, 0, 0),
			CFT_ENTRY(1807, -351, 0, 0), CFT_ENTRY(1936, -376, 0, 0),
			CFT_ENTRY(2065, -401, 0, 0), CFT_ENTRY(2194, -426, 0, 0),
			CFT_ENTRY(2324, -452, 0, 0), CFT_ENTRY(2453, -477, 0, 0),
			CFT_ENTRY(2582, -502, 0, 0), CFT_ENTRY(2711, -527, 0, 0),
			CFT_ENTRY(2840, -552, 0, 0), CFT_ENTRY(2969, -577, 0, 0),
			CFT_ENTRY(3098, -602, 0, 0), CFT_ENTRY(3227, -627, 0, 0),
			CFT_ENTRY(3356, -652, 0, 0), CFT_ENTRY(3485, -677, 0, 0),
			CFT_ENTRY(3614, -702, 0, 0), CFT_ENTRY(3744, -728, 0, 0),
			CFT_ENTRY(3873, -753, 0, 0), CFT_ENTRY(4002, -778, 0, 0),
			CFT_ENTRY(4131, -803, 0, 0), CFT_ENTRY(4260, -828, 0, 0),
			CFT_ENTRY(4389, -853, 0, 0), CFT_ENTRY(4518, -878, 0, 0),
			CFT_ENTRY(4647, -903, 0, 0), CFT_ENTRY(4776, -928, 0, 0),
			CFT_ENTRY(4905, -953, 0, 0), CFT_ENTRY(5034, -978, 0, 0),
			CFT_ENTRY(5164, -1004, 0, 0), CFT_ENTRY(5293, -1029, 0, 0),
			CFT_ENTRY(5422, -1054, 0, 0), CFT_ENTRY(5551, -1079, 0, 0),
			CFT_ENTRY(5680, -1104, 0, 0), CFT_ENTRY(5809, -1129, 0, 0),
			CFT_ENTRY(5938, -1154, 0, 0), CFT_ENTRY(6067, -1179, 0, 0),
			CFT_ENTRY(6196, -1204, 0, 0), CFT_ENTRY(6325, -1229, 0, 0),
			CFT_ENTRY(6454, -1254, 0, 0), CFT_ENTRY(6583, -1279, 0, 0),
			CFT_ENTRY(6713, -1305, 0, 0), CFT_ENTRY(6842, -1330, 0, 0),
			CFT_ENTRY(6971, -1355, 0, 0), CFT_ENTRY(7100, -1380, 0, 0),
			CFT_ENTRY(7229, -1405, 0, 0), CFT_ENTRY(7358, -1430, 0, 0),
			CFT_ENTRY(7487, -1455, 0, 0), CFT_ENTRY(7616, -1480, 0, 0),
			CFT_ENTRY(7745, -1505, 0, 0), CFT_ENTRY(7874, -1530, 0, 0),
			CFT_ENTRY(8003, -1555, 0, 0), CFT_ENTRY(8133, -1581, 0, 0),
			CFT_ENTRY(8262, -1606, 0, 0), CFT_ENTRY(8391, -1631, 0, 0),
			CFT_ENTRY(8520, -1656, 0, 0), CFT_ENTRY(8649, -1681, 0, 0),
			CFT_ENTRY(8778, -1706, 0, 0), CFT_ENTRY(8907, -1731, 0, 0),
			CFT_ENTRY(9036, -1756, 0, 0), CFT_ENTRY(9165, -1781, 0, 0),
			CFT_ENTRY(9294, -1806, 0, 0), CFT_ENTRY(9423, -1831, 0, 0),
			CFT_ENTRY(9553, -1857, 0, 0), CFT_ENTRY(9682, -1882, 0, 0),
			CFT_ENTRY(9811, -1907, 0, 0), CFT_ENTRY(9940, -1932, 0, 0),
			CFT_ENTRY(10069, -1957, 0, 0), CFT_ENTRY(10198, -1982, 0, 0),
			CFT_ENTRY(10327, -2007, 0, 0), CFT_ENTRY(10456, -2032, 0, 0),
			CFT_ENTRY(10585, -2057, 0, 0), CFT_ENTRY(10714, -2082, 0, 0),
			CFT_ENTRY(10843, -2107, 0, 0), CFT_ENTRY(10972, -2132, 0, 0),
			CFT_ENTRY(11102, -2158, 0, 0), CFT_ENTRY(11231, -2183, 0, 0),
			CFT_ENTRY(11360, -2208, 0, 0), CFT_ENTRY(11489, -2233, 0, 0),
			CFT_ENTRY(11618, -2258, 0, 0), CFT_ENTRY(11747, -2283, 0, 0),
			CFT_ENTRY(11876, -2308, 0, 0), CFT_ENTRY(12005, -2333, 0, 0),
			CFT_ENTRY(12134, -2358, 0, 0), CFT_ENTRY(12263, -2383, 0, 0),
			CFT_ENTRY(12392, -2408, 0, 0), CFT_ENTRY(12522, -2434, 0, 0),
			CFT_ENTRY(12651, -2459, 0, 0), CFT_ENTRY(12780, -2484, 0, 0),
			CFT_ENTRY(12909, -2509, 0, 0), CFT_ENTRY(13038, -2534, 0, 0),
			CFT_ENTRY(13167, -2559, 0, 0), CFT_ENTRY(13296, -2584, 0, 0),
			CFT_ENTRY(13425, -2609, 0, 0), CFT_ENTRY(13554, -2634, 0, 0),
			CFT_ENTRY(13683, -2659, 0, 0), CFT_ENTRY(13812, -2684, 0, 0),
			CFT_ENTRY(13942, -2710, 0, 0), CFT_ENTRY(14071, -2735, 0, 0),
			CFT_ENTRY(14200, -2760, 0, 0), CFT_ENTRY(14329, -2785, 0, 0),
			CFT_ENTRY(14458, -2810, 0, 0), CFT_ENTRY(14587, -2835, 0, 0),
			CFT_ENTRY(14716, -2860, 0, 0), CFT_ENTRY(14845, -2885, 0, 0),
			CFT_ENTRY(14974, -2910, 0, 0), CFT_ENTRY(15103, -2935, 0, 0),
			CFT_ENTRY(15232, -2960, 0, 0), CFT_ENTRY(15361, -2985, 0, 0),
			CFT_ENTRY(15491, -3011, 0, 0), CFT_ENTRY(15620, -3036, 0, 0),
			CFT_ENTRY(15749, -3061, 0, 0), CFT_ENTRY(15878, -3086, 0, 0),
			CFT_ENTRY(16007, -3111, 0, 0), CFT_ENTRY(16136, -3136, 0, 0),
			CFT_ENTRY(16265, -3161, 0, 0), CFT_ENTRY(16394, -3186, 0, 0)
		},
		{   // m_red
			CFT_ENTRY(0, 6660, -13074, 0), CFT_ENTRY(0, 6608, -12972, 0),
			CFT_ENTRY(0, 6556, -12870, 0), CFT_ENTRY(0, 6504, -12768, 0),
			CFT_ENTRY(0, 6452, -12666, 0), CFT_ENTRY(0, 6400, -12564, 0),
			CFT_ENTRY(0, 6348, -12462, 0), CFT_ENTRY(0, 6296, -12359, 0),
			CFT_ENTRY(0, 6244, -12257, 0), CFT_ENTRY(0, 6192, -12155, 0),
			CFT_ENTRY(0, 6140, -12053, 0), CFT_ENTRY(0, 6088, -11951, 0),
			CFT_ENTRY(0, 6036, -11849, 0), CFT_ENTRY(0, 5984, -11747, 0),
			CFT_ENTRY(0, 5932, -11644, 0), CFT_ENTRY(0, 5880, -11542, 0),
			CFT_ENTRY(0, 5828, -11440, 0), CFT_ENTRY(0, 5776, -11338, 0),
			CFT_ENTRY(0, 5724, -11236, 0), CFT_ENTRY(0, 5671, -11134, 0),
			CFT_ENTRY(0, 5619, -11032, 0), CFT_ENTRY(0, 5567, -10929, 0),
			CFT_ENTRY(0, 5515, -10827, 0), CFT_ENTRY(0, 5463, -10725, 0),
			CFT_ENTRY(0, 5411, -10623, 0), CFT_ENTRY(0, 5359, -10521, 0),
			CFT_ENTRY(0, 5307, -10419, 0), CFT_ENTRY(0, 5255, -10317, 0),
			CFT_ENTRY(0, 5203, -10214, 0), CFT_ENTRY(0, 5151, -10112, 0),
			CFT_ENTRY(0, 5099, -10010, 0), CFT_ENTRY(0, 5047, -9908, 0),
			CFT_ENTRY(0, 4995, -9806, 0), CFT_ENTRY(0, 4943, -9704, 0),
			CFT_ENTRY(0, 4891, -9602, 0), CFT_ENTRY(0, 4839, -9499, 0),
			CFT_ENTRY(0, 4787, -9397, 0), CFT_ENTRY(0, 4735, -9295, 0),
			CFT_ENTRY(0, 4683, -9193, 0), CFT_ENTRY(0, 4631, -9091, 0),
			CFT_ENTRY(0, 4579, -8989, 0), CFT_ENTRY(0, 4527, -8887, 0),
			CFT_ENTRY(0, 4475, -8784, 0), CFT_ENTRY(0, 4423, -8682, 0),
			CFT_ENTRY(0, 4371, -8580, 0), CFT_ENTRY(0, 4319, -8478, 0),
			CFT_ENTRY(0, 4267, -8376, 0), CFT_ENTRY(0, 4215, -8274, 0),
			CFT_ENTRY(0, 4163, -8172, 0), CFT_ENTRY(0, 4111, -8069, 0),
			CFT_ENTRY(0, 4058, -7967, 0), CFT_ENTRY(0, 4006, -7865, 0),
			CFT_ENTRY(0, 3954, -7763, 0), CFT_ENTRY(0, 3902, -7661, 0),
			CFT_ENTRY(0, 3850, -7559, 0), CFT_ENTRY(0, 3798, -7457, 0),
			CFT_ENTRY(0, 3746, -7354, 0), CFT_ENTRY(0, 3694, -7252, 0),
			CFT_ENTRY(0, 3642, -7150, 0), CFT_ENTRY(0, 3590, -7048, 0),
			CFT_ENTRY(0, 3538, -6946, 0), CFT_ENTRY(0, 3486, -6844, 0),
			CFT_ENTRY(0, 3434, -6742, 0), CFT_ENTRY(0, 3382, -6639, 0),
			CFT_ENTRY(0, 3330, -6537, 0), CFT_ENTRY(0, 3278, -6435, 0),
			CFT_ENTRY(0, 3226, -6333, 0), CFT_ENTRY(0, 3174, -6231, 0),
			CFT_ENTRY(0, 3122, -6129, 0), CFT_ENTRY(0, 3070, -6026, 0),
			CFT_ENTRY(0, 3018, -5924, 0), CFT_ENTRY(0, 2966, -5822, 0),
			CFT_ENTRY(0, 2914, -5720, 0), CFT_ENTRY(0, 2862, -5618, 0),
			CFT_ENTRY(0, 2810, -5516, 0), CFT_ENTRY(0, 2758, -5414, 0),
			CFT_ENTRY(0, 2706, -5311, 0), CFT_ENTRY(0, 2654, -5209, 0),
			CFT_ENTRY(0, 2602, -5107, 0), CFT_ENTRY(0, 2550, -5005, 0),
			CFT_ENTRY(0, 2498, -4903, 0), CFT_ENTRY(0, 2446, -4801, 0),
			CFT_ENTRY(0, 2393, -4699, 0), CFT_ENTRY(0, 2341, -4596, 0),
			CFT_ENTRY(0, 2289, -4494, 0), CFT_ENTRY(0, 2237, -4392, 0),
			CFT_ENTRY(0, 2185, -4290, 0), CFT_ENTRY(0, 2133, -4188, 0),
			CFT_ENTRY(0, 2081, -4086, 0), CFT_ENTRY(0, 2029, -3984, 0),
			CFT_ENTRY(0, 1977, -3881, 0), CFT_ENTRY(0, 1925, -3779, 0),
			CFT_ENTRY(0, 1873, -3677, 0), CFT_ENTRY(0, 1821, -3575, 0),
			CFT_ENTRY(0, 1769, -3473, 0), CFT_ENTRY(0, 1717, -3371, 0),
			CFT_ENTRY(0, 1665, -3269, 0), CFT_ENTRY(0, 1613, -3166, 0),
			CFT_ENTRY(0, 1561, -3064, 0), CFT_ENTRY(0, 1509, -2962, 0),
			CFT_ENTRY(0, 1457, -2860, 0), CFT_ENTRY(0, 1405, -2758, 0),
			CFT_ENTRY(0, 1353, -2656, 0), CFT_ENTRY(0, 1301, -2554, 0),
			CFT_ENTRY(0, 1249, -2451, 0), CFT_ENTRY(0, 1197, -2349, 0),
			CFT_ENTRY(0, 1145, -2247, 0), CFT_ENTRY(0, 1093, -2145, 0),
			CFT_ENTRY(0, 1041, -2043, 0), CFT_ENTRY(0, 989, -1941, 0),
			CFT_ENTRY(0, 937, -1839, 0), CFT_ENTRY(0, 885, -1736, 0),
			CFT_ENTRY(0, 833, -1634, 0), CFT_ENTRY(0, 780, -1532, 0),
			CFT_ENTRY(0, 728, -1430, 0), CFT_ENTRY(0, 676, -1328, 0),
			CFT_ENTRY(0, 624, -1226, 0), CFT_ENTRY(0, 572, -1124, 0),
			CFT_ENTRY(0, 520, -1021, 0), CFT_ENTRY(0, 468, -919, 0),
			CFT_ENTRY(0, 416, -817, 0), CFT_ENTRY(0, 364, -715, 0),
			CFT_ENTRY(0, 312, -613, 0), CFT_ENTRY(0, 260, -511, 0),
			CFT_ENTRY(0, 208, -409, 0), CFT_ENTRY(0, 156, -306, 0),
			CFT_ENTRY(0, 104, -204, 0), CFT_ENTRY(0, 52, -102, 0),
			CFT_ENTRY(0, 0, 0, 0), CFT_ENTRY(0, -52, 102, 0),
			CFT_ENTRY(0, -104, 204, 0), CFT_ENTRY(0, -156, 306, 0),
			CFT_ENTRY(0, -208, 409, 0), CFT_ENTRY(0, -260, 511, 0),
			CFT_ENTRY(0, -312, 613, 0), CFT_ENTRY(0, -364, 715, 0),
			CFT_ENTRY(0, -416, 817, 0), CFT_ENTRY(0, -468, 919, 0),
			CFT_ENTRY(0, -520, 1021, 0), CFT_ENTRY(0, -572, 1124, 0),
			CFT_ENTRY(0, -624, 1226, 0), CFT_ENTRY(0, -676, 1328, 0),
			CFT_ENTRY(0, -728, 1430, 0), CFT_ENTRY(0, -780, 1532, 0),
			CFT_ENTRY(0, -833, 1634, 0), CFT_ENTRY(0, -885, 1736, 0),
			CFT_ENTRY(0, -937, 1839, 0), CFT_ENTRY(0, -989, 1941, 0),
			CFT_ENTRY(0, -1041, 2043, 0), CFT_ENTRY(0, -1093, 2145, 0),
			CFT_ENTRY(0, -1145, 2247, 0), CFT_ENTRY(0, -1197, 2349, 0),
			CFT_ENTRY(0, -1249, 2451, 0), CFT_ENTRY(0, -1301, 2554, 0),
			CFT_ENTRY(0, -1353, 2656, 0), CFT_ENTRY(0, -1405, 2758, 0),
			CFT_ENTRY(0, -1457, 2860, 0), CFT_ENTRY(0, -1509, 2962, 0),
			CFT_ENTRY(0, -1561, 3064, 0), CFT_ENTRY(0, -1613, 3166, 0),
			CFT_ENTRY(0, -1665, 3269, 0), CFT_ENTRY(0, -1717, 3371, 0),
			CFT_ENTRY(0, -1769, 3473, 0), CFT_ENTRY(0, -1821, 3575, 0),
			CFT_ENTRY(0, -1873, 3677, 0), CFT_ENTRY(0, -1925, 3779, 0),
			CFT_ENTRY(0, -1977, 3881, 0), CFT_ENTRY(0, -2029, 3984, 0),
			CFT_ENTRY(0, -2081, 4086, 0), CFT_ENTRY(0, -2133, 4188, 0),
			CFT_ENTRY(0, -2185, 4290, 0), CFT_ENTRY(0, -2237, 4392, 0),
			CFT_ENTRY(0, -2289, 4494, 0), CFT_ENTRY(0, -2341, 4596, 0),
			CFT_ENTRY(0, -2393, 4699, 0), CFT_ENTRY(0, -2446, 4801, 0),
			CFT_ENTRY(0, -2498, 4903, 0), CFT_ENTRY(0, -2550, 5005, 0),
			CFT_ENTRY(0, -2602, 5107, 0), CFT_ENTRY(0, -2654, 5209, 0),
			CFT_ENTRY(0, -2706, 5311, 0), CFT_ENTRY(0, -2758, 5414, 0),
			CFT_ENTRY(0, -2810, 5516, 0), CFT_ENTRY(0, -2862, 5618, 0),
			CFT_ENTRY(0, -2914, 5720, 0), CFT_ENTRY(0, -2966, 5822, 0),
			CFT_ENTRY(0, -3018, 5924, 0), CFT_ENTRY(0, -3070, 6026, 0),
			CFT_ENTRY(0, -3122, 6129, 0), CFT_ENTRY(0, -3174, 6231, 0),
			CFT_ENTRY(0, -3226, 6333, 0), CFT_ENTRY(0, -3278, 6435, 0),
			CFT_ENTRY(0, -3330, 6537, 0), CFT_ENTRY(0, -3382, 6639, 0),
			CFT_ENTRY(0, -3434, 6742, 0), CFT_ENTRY(0, -3486, 6844, 0),
			CFT_ENTRY(0, -3538, 6946, 0), CFT_ENTRY(0, -3590, 7048, 0),
			CFT_ENTRY(0, -3642, 7150, 0), CFT_ENTRY(0, -3694, 7252, 0),
			CFT_ENTRY(0, -3746, 7354, 0), CFT_ENTRY(0, -3798, 7457, 0),
			CFT_ENTRY(0, -3850, 7559, 0), CFT_ENTRY(0, -3902, 7661, 0),
			CFT_ENTRY(0, -3954, 7763, 0), CFT_ENTRY(0, -4006, 7865, 0),
			CFT_ENTRY(0, -4058, 7967, 0), CFT_ENTRY(0, -4111, 8069, 0),
			CFT_ENTRY(0, -4163, 8172, 0), CFT_ENTRY(0, -4215, 8274, 0),
			CFT_ENTRY(0, -4267, 8376, 0), CFT_ENTRY(0, -4319, 8478, 0),
			CFT_ENTRY(0, -4371, 8580, 0), CFT_ENTRY(0, -4423, 8682, 0),
			CFT_ENTRY(0, -4475, 8784, 0), CFT_ENTRY(0, -4527, 8887, 0),
			CFT_ENTRY(0, -4579, 8989, 0), CFT_ENTRY(0, -4631, 9091, 0),
			CFT_ENTRY(0, -4683, 9193, 0), CFT_ENTRY(0, -4735, 9295, 0),
			CFT_ENTRY(0, -4787, 9397, 0), CFT_ENTRY(0, -4839, 9499, 0),
			CFT_ENTRY(0, -4891, 9602, 0), CFT_ENTRY(0, -4943, 9704, 0),
			CFT_ENTRY(0, -4995, 9806, 0), CFT_ENTRY(0, -5047, 9908, 0),
			CFT_ENTRY(0, -5099, 10010, 0), CFT_ENTRY(0, -5151, 10112, 0),
			CFT_ENTRY(0, -5203, 10214, 0), CFT_ENTRY(0, -5255, 10317, 0),
			CFT_ENTRY(0, -5307, 10419, 0), CFT_ENTRY(0, -5359, 10521, 0),
			CFT_ENTRY(0, -5411, 10623, 0), CFT_ENTRY(0, -5463, 10725, 0),
			CFT_ENTRY(0, -5515, 10827, 0), CFT_ENTRY(0, -5567, 10929, 0),
			CFT_ENTRY(0, -5619, 11032, 0), CFT_ENTRY(0, -5671, 11134, 0),
			CFT_ENTRY(0, -5724, 11236, 0), CFT_ENTRY(0, -5776, 11338, 0),
			CFT_ENTRY(0, -5828, 11440, 0), CFT_ENTRY(0, -5880, 11542, 0),
			CFT_ENTRY(0, -5932, 11644, 0), CFT_ENTRY(0, -5984, 11747, 0),
			CFT_ENTRY(0, -6036, 11849, 0), CFT_ENTRY(0, -6088, 11951, 0),
			CFT_ENTRY(0, -6140, 12053, 0), CFT_ENTRY(0, -6192, 12155, 0),
			CFT_ENTRY(0, -6244, 12257, 0), CFT_ENTRY(0, -6296, 12359, 0),
			CFT_ENTRY(0, -6348, 12462, 0), CFT_ENTRY(0, -6400, 12564, 0),
			CFT_ENTRY(0, -6452, 12666, 0), CFT_ENTRY(0, -6504, 12768, 0),
			CFT_ENTRY(0, -6556, 12870, 0), CFT_ENTRY(0, -6608, 12972, 0)
		}
	};    // 0x00BBD1E8
}

#undef CFT_ENTRY

extern "C"
{
	const char* g_criCft_VersionString;                             // 0x00CDA508
	extern const char* g_cft_FunctionName = "This CFT function doesn't support the function to get own name";                                 // 0x00BBD038
}

extern "C"
{
	// the colour converter's tables built
	void CFT_Init()
	{
		g_criCft_VersionString = "\nCRI CFT/PCx86 Ver.2.13 Build:Mar 19 2009 16:01:09\n\0Append: MSC1400\n";
		CFT_Ycc420plnToArgb8888Init();
		CFT_Ycc420plnToArgb8888IntInit();
		CFT_Ycc420plnToArgb8888PrgInit();
		CFT_Ycc420plnTo8888CombiInit();
		CFT_Ycc420plnToRgb565Init();
		CFT_Ycc420plnToRgb555Init();
	}

	void CFTCOM_SetCftFunctionName(const char* name)
	{
		g_cft_FunctionName = name;
	}

	void criCft_InitAlpha()
	{
		criVdec_SetInterface(criVmpv_GetInterface());
	}

	// an alpha plane copied into the alpha bytes of a 32-bit image
	void cft_CopyAlpha(const CriCftYccPlanes* source, int offset, const CriMvPlane* image)
	{
		const int width = static_cast<int>(image->m_width);
		const int pitch = static_cast<int>(image->m_pitch);
		unsigned char* to = image->m_data + offset;
		const int sourcePitch = source->m_pitch[0];
		const unsigned char* from = source->m_plane[0];
		for (int row = static_cast<int>(image->m_height); 0 < row; --row)
		{
			for (int i = width; 0 < i; --i)
			{
				*to = *from;
				++from;
				to += 4;
			}
			to += pitch - width * 4;
			from += sourcePitch - width;
		}
	}

	// as cft_CopyAlpha, each value through the table given
	void cft_CopyAlphaByTable(const CriCftYccPlanes* source, const unsigned char* table, int offset, const CriMvPlane* image)
	{
		const int width = static_cast<int>(image->m_width);
		const int pitch = static_cast<int>(image->m_pitch);
		unsigned char* to = image->m_data + offset;
		const int sourcePitch = source->m_pitch[0];
		const unsigned char* from = source->m_plane[0];
		for (int row = static_cast<int>(image->m_height); 0 < row; --row)
		{
			for (int i = width; 0 < i; --i)
			{
				*to = table[*from];
				++from;
				to += 4;
			}
			to += pitch - width * 4;
			from += sourcePitch - width;
		}
	}

	// a movie's alpha plane into the image's alpha bytes (directly, or through its table)
	void criCft_ConvertAlpha(const CriMvPlyYuvBuffers* source, const CriMvPlyImageBuffer* target, const unsigned char* const* table)
	{
		CriCftYccPlanes planes;
		for (int i = 0; i < 3; ++i)
		{
			planes.m_plane[i] = source->m_planes[i].m_data;
			planes.m_pitch[i] = static_cast<int>(source->m_planes[i].m_pitch);
		}
		const CriMvPlane image = target->m_plane;
		if (*table == 0)
		{
			cft_CopyAlpha(&planes, 3, &image);
			return;
		}
		cft_CopyAlphaByTable(&planes, *table, 3, &image);
	}

	void cft_sse_Ycc420plnToArgb8888UserTable(const CriCftYccPlanes* planes, const CriMvPlane* image, const CriCftTable* table, int pitch, int stride)
	{
		CFTCOM_SetCftFunctionName("cft_sse_Ycc420plnToArgb8888UserTable");
		const CriCftTable* yccTable = table;
		const unsigned char* luma0 = planes->m_plane[0];
		const unsigned char* blue = planes->m_plane[1];
		unsigned char* out0 = image->m_data;
		const unsigned char* luma1 = luma0 + planes->m_pitch[0];
		const unsigned char* red = planes->m_plane[2];
		unsigned char* out1 = out0 + pitch;
		int halfWidth = static_cast<int>(image->m_width) / 2;
		int rows = static_cast<int>(image->m_height) / 2;
		int lumaStep = planes->m_pitch[0] * 2;
		int redStep = planes->m_pitch[2];
		int blueStep = planes->m_pitch[1];
		int outStep = stride;
		__asm
		{
			mov edx, 0xff
			mov esi, yccTable
			mov ebx, halfWidth
L1:
			mov ecx, 0
L2:
			mov edi, luma0
			movq mm0, qword ptr [edi + ecx*2]
			movq mm1, qword ptr [edi + ecx*2 + 8]
			mov edi, luma1
			movq mm2, qword ptr [edi + ecx*2]
			movq mm3, qword ptr [edi + ecx*2 + 8]
			mov edi, blue
			movq mm4, qword ptr [edi + ecx]
			mov edi, red
			movq mm5, qword ptr [edi + ecx]
			mov edi, out0
			mov ebx, out1
			pextrw eax, mm4, 0
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 0
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm0, 0
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8], mm6
			movq mm6, mm7
			pextrw eax, mm0, 0
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 4], mm6
			movq mm6, mm7
			pextrw eax, mm2, 0
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8], mm6
			pextrw eax, mm2, 0
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 4], mm7
			pextrw eax, mm4, 0
			shr eax, 8
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 0
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm0, 1
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 8], mm6
			movq mm6, mm7
			pextrw eax, mm0, 1
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0xc], mm6
			movq mm6, mm7
			pextrw eax, mm2, 1
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 8], mm6
			pextrw eax, mm2, 1
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0xc], mm7
			pextrw eax, mm4, 1
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 1
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm0, 2
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x10], mm6
			movq mm6, mm7
			pextrw eax, mm0, 2
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x14], mm6
			movq mm6, mm7
			pextrw eax, mm2, 2
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x10], mm6
			pextrw eax, mm2, 2
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x14], mm7
			pextrw eax, mm4, 1
			shr eax, 8
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 1
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm0, 3
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x18], mm6
			movq mm6, mm7
			pextrw eax, mm0, 3
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x1c], mm6
			movq mm6, mm7
			pextrw eax, mm2, 3
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x18], mm6
			pextrw eax, mm2, 3
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x1c], mm7
			pextrw eax, mm4, 2
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 2
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm1, 0
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x20], mm6
			movq mm6, mm7
			pextrw eax, mm1, 0
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x24], mm6
			movq mm6, mm7
			pextrw eax, mm3, 0
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x20], mm6
			pextrw eax, mm3, 0
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x24], mm7
			pextrw eax, mm4, 2
			shr eax, 8
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 2
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm1, 1
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x28], mm6
			movq mm6, mm7
			pextrw eax, mm1, 1
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x2c], mm6
			movq mm6, mm7
			pextrw eax, mm3, 1
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x28], mm6
			pextrw eax, mm3, 1
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x2c], mm7
			pextrw eax, mm4, 3
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 3
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm1, 2
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x30], mm6
			movq mm6, mm7
			pextrw eax, mm1, 2
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x34], mm6
			movq mm6, mm7
			pextrw eax, mm3, 2
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x30], mm6
			pextrw eax, mm3, 2
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x34], mm7
			pextrw eax, mm4, 3
			shr eax, 8
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			pextrw eax, mm5, 3
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm7
			pextrw eax, mm1, 3
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x38], mm6
			movq mm6, mm7
			pextrw eax, mm1, 3
			shr eax, 8
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x3c], mm6
			movq mm6, mm7
			pextrw eax, mm3, 3
			and eax, edx
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x38], mm6
			pextrw eax, mm3, 3
			shr eax, 8
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x3c], mm7
			mov edi, luma0
			prefetcht0 byte ptr [edi + ecx*2 + 0x10]
			add ecx, 8
			cmp ecx, halfWidth
			jl L2
			mov eax, luma0
			add eax, lumaStep
			mov luma0, eax
			mov eax, luma1
			add eax, lumaStep
			mov luma1, eax
			mov eax, red
			add eax, redStep
			mov red, eax
			mov eax, blue
			add eax, blueStep
			mov blue, eax
			mov eax, out0
			add eax, outStep
			mov out0, eax
			mov eax, out1
			add eax, outStep
			mov out1, eax
			mov eax, rows
			dec eax
			mov rows, eax
			jne L1
			emms
		}
	}

	void cft_mmx_Ycc420plnToArgb8888UserTable(const CriCftYccPlanes* planes, const CriMvPlane* image, const CriCftTable* table, int pitch, int stride)
	{
		CFTCOM_SetCftFunctionName("cft_mmx_Ycc420plnToArgb8888UserTable");
		const CriCftTable* yccTable = table;
		const unsigned char* luma0 = planes->m_plane[0];
		const unsigned char* blue = planes->m_plane[1];
		unsigned char* out0 = image->m_data;
		const unsigned char* luma1 = luma0 + planes->m_pitch[0];
		const unsigned char* red = planes->m_plane[2];
		unsigned char* out1 = out0 + pitch;
		int halfWidth = static_cast<int>(image->m_width) / 2;
		int rows = static_cast<int>(image->m_height) / 2;
		int lumaStep = planes->m_pitch[0] * 2;
		int redStep = planes->m_pitch[2];
		int blueStep = planes->m_pitch[1];
		int outStep = stride;
		__asm
		{
			mov edx, 0xff
			mov esi, yccTable
			mov ebx, halfWidth
L1:
			mov ecx, 0
L2:
			mov edi, luma0
			movq mm0, qword ptr [edi + ecx*2]
			movq mm1, qword ptr [edi + ecx*2 + 8]
			mov edi, luma1
			movq mm2, qword ptr [edi + ecx*2]
			movq mm3, qword ptr [edi + ecx*2 + 8]
			mov edi, blue
			movq mm4, qword ptr [edi + ecx]
			mov edi, red
			movq mm5, qword ptr [edi + ecx]
			mov edi, out0
			mov ebx, out1
			movd eax, mm4
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movd eax, mm5
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movd eax, mm0
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8], mm6
			movd eax, mm0
			shr eax, 8
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 4], mm6
			movd eax, mm2
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8], mm6
			movd eax, mm2
			shr eax, 8
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 4], mm7
			movd eax, mm4
			shr eax, 8
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movd eax, mm5
			shr eax, 8
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movd eax, mm0
			shr eax, 0x10
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 8], mm6
			movd eax, mm0
			shr eax, 0x18
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0xc], mm6
			movd eax, mm2
			shr eax, 0x10
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 8], mm6
			movd eax, mm2
			shr eax, 0x18
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0xc], mm7
			movd eax, mm4
			shr eax, 0x10
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movd eax, mm5
			shr eax, 0x10
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm0
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x10], mm6
			movq mm6, mm0
			psrlq mm6, 0x28
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x14], mm6
			movq mm6, mm2
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x10], mm6
			movq mm6, mm2
			psrlq mm6, 0x28
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x14], mm7
			movd eax, mm4
			shr eax, 0x10
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movd eax, mm5
			shr eax, 0x10
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm0
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x18], mm6
			movq mm6, mm0
			psrlq mm6, 0x38
			movd eax, mm6
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x1c], mm6
			movq mm6, mm2
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x18], mm6
			movq mm6, mm2
			psrlq mm6, 0x38
			movd eax, mm6
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x1c], mm7
			movq mm6, mm4
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movq mm6, mm5
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movd eax, mm1
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x20], mm6
			movd eax, mm1
			shr eax, 8
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x24], mm6
			movd eax, mm3
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x20], mm6
			movd eax, mm3
			shr eax, 8
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x24], mm7
			movq mm6, mm4
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movq mm6, mm5
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movd eax, mm1
			shr eax, 0x10
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x28], mm6
			movd eax, mm1
			shr eax, 0x18
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x2c], mm6
			movd eax, mm3
			shr eax, 0x10
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x28], mm6
			movd eax, mm3
			shr eax, 0x18
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x2c], mm7
			movq mm6, mm4
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movq mm6, mm5
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm1
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x30], mm6
			movq mm6, mm1
			psrlq mm6, 0x28
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x34], mm6
			movq mm6, mm3
			psrlq mm6, 0x20
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x30], mm6
			movq mm6, mm3
			psrlq mm6, 0x28
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x34], mm7
			movq mm6, mm4
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm7, qword ptr [esi + eax*8 + 0x800]
			movq mm6, mm5
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			paddw mm7, qword ptr [esi + eax*8 + 0x1000]
			movq mm6, mm1
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x38], mm6
			movq mm6, mm1
			psrlq mm6, 0x38
			movd eax, mm6
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [edi + ecx*8 + 0x3c], mm6
			movq mm6, mm3
			psrlq mm6, 0x30
			movd eax, mm6
			and eax, edx
			movq mm6, mm7
			paddw mm6, qword ptr [esi + eax*8]
			psraw mm6, 6
			packuswb mm6, mm6
			movd dword ptr [ebx + ecx*8 + 0x38], mm6
			movq mm6, mm3
			psrlq mm6, 0x38
			movd eax, mm6
			paddw mm7, qword ptr [esi + eax*8]
			psraw mm7, 6
			packuswb mm7, mm7
			movd dword ptr [ebx + ecx*8 + 0x3c], mm7
			add ecx, 8
			cmp ecx, halfWidth
			jl L2
			mov eax, luma0
			add eax, lumaStep
			mov luma0, eax
			mov eax, luma1
			add eax, lumaStep
			mov luma1, eax
			mov eax, red
			add eax, redStep
			mov red, eax
			mov eax, blue
			add eax, blueStep
			mov blue, eax
			mov eax, out0
			add eax, outStep
			mov out0, eax
			mov eax, out1
			add eax, outStep
			mov out1, eax
			mov eax, rows
			dec eax
			mov rows, eax
			jne L1
			emms
		}
	}

	// the converter the processor supports
	void cft_Ycc420plnToArgb8888UserTable(const CriCftYccPlanes* planes, const CriMvPlane* image, const CriCftTable* table)
	{
		const int pitch = static_cast<int>(image->m_pitch);
		if (cft_IsSse() != 0)
		{
			cft_sse_Ycc420plnToArgb8888UserTable(planes, image, table, pitch, pitch * 2);
			return;
		}
		if (cft_IsMmx() != 0)
		{
			cft_mmx_Ycc420plnToArgb8888UserTable(planes, image, table, pitch, pitch * 2);
		}
	}

	// a movie frame's planes to a 32-bit image
	void criCft_ConvertYcc420ToArgb8888(const CriMvPlyYuvBuffers* source, const CriMvPlyImageBuffer* target, const CriCftTable* const* table)
	{
		CriCftYccPlanes planes;
		for (int i = 0; i < 3; ++i)
		{
			planes.m_plane[i] = source->m_planes[i].m_data;
			planes.m_pitch[i] = static_cast<int>(source->m_planes[i].m_pitch);
		}
		const CriMvPlane image = target->m_plane;
		if (*table == 0)
		{
			cft_Ycc420plnToArgb8888UserTable(&planes, &image, &g_cft_DefaultTable);
			return;
		}
		cft_Ycc420plnToArgb8888UserTable(&planes, &image, *table);
	}
}  // extern "C"

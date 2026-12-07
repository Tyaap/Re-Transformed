#pragma once
// Hand-written. The engine's texture formats (SlTexture::m_format): the index of g_SlTextureFormats
// (SlTexture_Platform.cpp), which gives each its Direct3D 9 format and bits per pixel.
// 14 has the same Direct3D format as 13 on PC; the table has 22 rows, 18-21 empty.
// Known: the values and their Direct3D formats. Assumed: the enumerator names (the PC build has none).
enum SlTextureFormat
{
	SlTextureFormat_Unknown = 0,
	SlTextureFormat_A8R8G8B8 = 1,
	SlTextureFormat_L8 = 2,
	SlTextureFormat_G16R16 = 3,
	SlTextureFormat_DXT1 = 4,
	SlTextureFormat_DXT3 = 5,
	SlTextureFormat_DXT5 = 6,
	SlTextureFormat_D16 = 7,
	SlTextureFormat_D24S8 = 8,
	SlTextureFormat_D32 = 9,
	SlTextureFormat_INTZ = 10,
	SlTextureFormat_R16F = 11,
	SlTextureFormat_G16R16F = 12,
	SlTextureFormat_A16B16G16R16F = 13,
	SlTextureFormat_A16B16G16R16F_2 = 14,
	SlTextureFormat_R32F = 15,
	SlTextureFormat_G32R32F = 16,
	SlTextureFormat_A32B32G32R32F = 17,
};

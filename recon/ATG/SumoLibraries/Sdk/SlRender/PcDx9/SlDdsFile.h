#pragma once
// Hand-written: the start of a DDS file image (the "DDS " magic, then the DDS_HEADER fields the
// PC texture code reads). A texture made from a file keeps the image at SlTexture_Platform +0x1C;
// SlTexturePlatform_CreateFromFileInMemory reads the depth and the mip count.
// The layout is the public DDS format; the struct name is descriptive.
struct SlDdsFile
{
	unsigned int m_magic;           // +0x00 "DDS "
	unsigned int m_size;            // +0x04 124
	unsigned int m_flags;           // +0x08
	unsigned int m_height;          // +0x0C
	unsigned int m_width;           // +0x10
	unsigned int m_pitchOrLinearSize; // +0x14
	unsigned int m_depth;           // +0x18
	unsigned int m_mipMapCount;     // +0x1C
};

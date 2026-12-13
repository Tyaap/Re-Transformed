// Not in the original game: textures from DDS files without D3DX (see SlDdsTexture_Platform.h).
#include "SlDdsTexture_Platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <zlib.h>
#include <share.h>

namespace
{
	const unsigned int kDdsMagic = 0x20534444u;  // "DDS "
	const unsigned int kHeaderSize = 128;        // the magic and the 124-byte header
	enum
	{
		kFlagDepth = 0x800000,
		kFlagMipMapCount = 0x20000,
		kPixelAlphaPixels = 0x1,
		kPixelAlpha = 0x2,
		kPixelFourCC = 0x4,
		kPixelRgb = 0x40,
		kPixelLuminance = 0x20000,
		kPixelBumpDuDv = 0x80000,
		kCaps2CubeMap = 0x200,
		kCaps2CubeFaces = 0xFC00,  // +X, -X, +Y, -Y, +Z, -Z from bit 10
		kCaps2Volume = 0x200000
	};
	const HRESULT kInvalidData = static_cast<HRESULT>(0x88760B54u);  // D3DXERR_INVALIDDATA, as D3DX gave for a bad file
	const D3DFORMAT kFormatAti1 = static_cast<D3DFORMAT>(MAKEFOURCC('A', 'T', 'I', '1'));
	const D3DFORMAT kFormatAti2 = static_cast<D3DFORMAT>(MAKEFOURCC('A', 'T', 'I', '2'));

	inline unsigned int Read32(const unsigned char* bytes)
	{
		unsigned int value;
		memcpy(&value, bytes, 4);
		return value;
	}

	inline unsigned int AtLeast1(unsigned int value)
	{
		return value != 0 ? value : 1;
	}

	inline unsigned int RoundUpToPowerOf2(unsigned int value)
	{
		unsigned int power = 1;
		while (power < value)
		{
			power <<= 1;
		}
		return power;
	}

	// the levels a texture of this size can have
	unsigned int MostLevels(unsigned int width, unsigned int height, unsigned int depth)
	{
		unsigned int largest = width > height ? width : height;
		largest = largest > depth ? largest : depth;
		unsigned int levels = 1;
		while (largest > 1)
		{
			largest >>= 1;
			++levels;
		}
		return levels;
	}

	bool IsBlockFormat(D3DFORMAT format)
	{
		return format == D3DFMT_DXT1 || format == D3DFMT_DXT2 || format == D3DFMT_DXT3 || format == D3DFMT_DXT4 || format == D3DFMT_DXT5 ||
			format == kFormatAti1 || format == kFormatAti2;
	}

	// bits a pixel, or bytes a 4x4 block for a block format; 0 for a format not handled
	unsigned int FormatSize(D3DFORMAT format)
	{
		switch (format)
		{
		case D3DFMT_DXT1:
			return 8;
		case D3DFMT_DXT2:
		case D3DFMT_DXT3:
		case D3DFMT_DXT4:
		case D3DFMT_DXT5:
			return 16;
		case D3DFMT_A32B32G32R32F:
			return 128;
		case D3DFMT_A16B16G16R16:
		case D3DFMT_Q16W16V16U16:
		case D3DFMT_A16B16G16R16F:
		case D3DFMT_G32R32F:
			return 64;
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
		case D3DFMT_A8B8G8R8:
		case D3DFMT_X8B8G8R8:
		case D3DFMT_G16R16:
		case D3DFMT_A2B10G10R10:
		case D3DFMT_A2R10G10B10:
		case D3DFMT_G16R16F:
		case D3DFMT_R32F:
		case D3DFMT_Q8W8V8U8:
		case D3DFMT_V16U16:
			return 32;
		case D3DFMT_R8G8B8:
			return 24;
		case D3DFMT_R5G6B5:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_X4R4G4B4:
		case D3DFMT_A8R3G3B2:
		case D3DFMT_A8L8:
		case D3DFMT_L16:
		case D3DFMT_V8U8:
		case D3DFMT_R16F:
		case D3DFMT_CxV8U8:
			return 16;
		case D3DFMT_R3G3B2:
		case D3DFMT_L8:
		case D3DFMT_A8:
		case D3DFMT_A4L4:
			return 8;
		default:
			if (format == kFormatAti1)
			{
				return 8;
			}
			if (format == kFormatAti2)
			{
				return 16;
			}
			return 0;
		}
	}

	struct MaskedFormat
	{
		unsigned int m_bits, m_red, m_green, m_blue, m_alpha;
		D3DFORMAT m_format;  // with alpha
		D3DFORMAT m_opaque;  // with the alpha bits unused
	};
	const MaskedFormat kRgbFormats[] = {
		{ 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8 },
		{ 32, 0xFF, 0xFF00, 0xFF0000, 0xFF000000, D3DFMT_A8B8G8R8, D3DFMT_X8B8G8R8 },
		{ 32, 0xFFFF, 0xFFFF0000, 0, 0, D3DFMT_G16R16, D3DFMT_G16R16 },
		{ 32, 0x3FF, 0xFFC00, 0x3FF00000, 0xC0000000, D3DFMT_A2B10G10R10, D3DFMT_A2B10G10R10 },
		{ 32, 0x3FF00000, 0xFFC00, 0x3FF, 0xC0000000, D3DFMT_A2R10G10B10, D3DFMT_A2R10G10B10 },
		{ 24, 0xFF0000, 0xFF00, 0xFF, 0, D3DFMT_R8G8B8, D3DFMT_R8G8B8 },
		{ 16, 0xF800, 0x7E0, 0x1F, 0, D3DFMT_R5G6B5, D3DFMT_R5G6B5 },
		{ 16, 0x7C00, 0x3E0, 0x1F, 0x8000, D3DFMT_A1R5G5B5, D3DFMT_X1R5G5B5 },
		{ 16, 0xF00, 0xF0, 0xF, 0xF000, D3DFMT_A4R4G4B4, D3DFMT_X4R4G4B4 },
		{ 16, 0xE0, 0x1C, 0x3, 0xFF00, D3DFMT_A8R3G3B2, D3DFMT_A8R3G3B2 },
		{ 8, 0xE0, 0x1C, 0x3, 0, D3DFMT_R3G3B2, D3DFMT_R3G3B2 },
	};

	// the format of the file's pixel format block (at +0x4C)
	D3DFORMAT FileFormat(const unsigned char* pixelFormat)
	{
		const unsigned int flags = Read32(pixelFormat + 4);
		const unsigned int fourCC = Read32(pixelFormat + 8);
		const unsigned int bits = Read32(pixelFormat + 12);
		const unsigned int red = Read32(pixelFormat + 16);
		const unsigned int green = Read32(pixelFormat + 20);
		const unsigned int blue = Read32(pixelFormat + 24);
		const unsigned int alpha = (flags & kPixelAlphaPixels) != 0 ? Read32(pixelFormat + 28) : 0;
		if ((flags & kPixelFourCC) != 0)
		{
			// a block format, or a Direct3D format number (the float and 16-bit formats)
			const D3DFORMAT format = static_cast<D3DFORMAT>(fourCC);
			return FormatSize(format) != 0 && (fourCC < 256 || IsBlockFormat(format)) ? format : D3DFMT_UNKNOWN;
		}
		if ((flags & kPixelRgb) != 0)
		{
			for (unsigned int i = 0; i < sizeof(kRgbFormats) / sizeof(kRgbFormats[0]); ++i)
			{
				const MaskedFormat& entry = kRgbFormats[i];
				if (entry.m_bits == bits && entry.m_red == red && entry.m_green == green && entry.m_blue == blue)
				{
					if (alpha == 0)
					{
						return entry.m_opaque;
					}
					return alpha == entry.m_alpha ? entry.m_format : D3DFMT_UNKNOWN;
				}
			}
			return D3DFMT_UNKNOWN;
		}
		if ((flags & kPixelLuminance) != 0)
		{
			if (bits == 8)
			{
				return alpha == 0xF0 ? D3DFMT_A4L4 : D3DFMT_L8;
			}
			if (bits == 16)
			{
				return alpha == 0xFF00 ? D3DFMT_A8L8 : D3DFMT_L16;
			}
			return D3DFMT_UNKNOWN;
		}
		if ((flags & kPixelAlpha) != 0)
		{
			return bits == 8 ? D3DFMT_A8 : D3DFMT_UNKNOWN;
		}
		if ((flags & kPixelBumpDuDv) != 0)
		{
			if (bits == 16)
			{
				return D3DFMT_V8U8;
			}
			if (bits == 32)
			{
				return red == 0xFFFF ? D3DFMT_V16U16 : D3DFMT_Q8W8V8U8;
			}
		}
		return D3DFMT_UNKNOWN;
	}

	// what a file holds
	struct DdsImage
	{
		const unsigned char* m_data;  // face 0's first level
		const unsigned char* m_end;
		D3DFORMAT m_fileFormat;
		D3DFORMAT m_format;  // the texture's: the file's unless the device cannot use it
		unsigned int m_width;
		unsigned int m_height;
		unsigned int m_depth;
		unsigned int m_levels;
		unsigned int m_faces;  // cube map faces in the file, from bit 0 (+X); 0 for no cube map
	};

	// a level's row of pixels, or of 4x4 blocks, in bytes, and its rows
	unsigned int RowBytes(D3DFORMAT format, unsigned int width)
	{
		return IsBlockFormat(format) ? AtLeast1((width + 3) / 4) * FormatSize(format) : (width * FormatSize(format) + 7) / 8;
	}

	unsigned int Rows(D3DFORMAT format, unsigned int height)
	{
		return IsBlockFormat(format) ? AtLeast1((height + 3) / 4) : height;
	}

	// the bytes of the file's level (all its slices)
	unsigned int FileLevelSize(const DdsImage& image, unsigned int level)
	{
		return RowBytes(image.m_fileFormat, AtLeast1(image.m_width >> level)) * Rows(image.m_fileFormat, AtLeast1(image.m_height >> level)) *
			AtLeast1(image.m_depth >> level);
	}

	bool CanSample(IDirect3DDevice9* device, D3DRESOURCETYPE type, D3DFORMAT format)
	{
		IDirect3D9* direct3D = 0;
		if (FAILED(device->GetDirect3D(&direct3D)))
		{
			return true;
		}
		D3DDEVICE_CREATION_PARAMETERS creation;
		D3DDISPLAYMODE mode;
		bool can = true;
		if (SUCCEEDED(device->GetCreationParameters(&creation)) && SUCCEEDED(device->GetDisplayMode(0, &mode)))
		{
			can = SUCCEEDED(direct3D->CheckDeviceFormat(creation.AdapterOrdinal, creation.DeviceType, mode.Format, 0, type, format));
		}
		direct3D->Release();
		return can;
	}

	HRESULT ReadDds(IDirect3DDevice9* device, const void* file, unsigned int size, D3DRESOURCETYPE type, DdsImage& image)
	{
		const unsigned char* const bytes = static_cast<const unsigned char*>(file);
		if (bytes == 0 || size < kHeaderSize || Read32(bytes) != kDdsMagic || Read32(bytes + 4) != 124)
		{
			return kInvalidData;
		}
		const unsigned int flags = Read32(bytes + 8);
		const unsigned int caps2 = Read32(bytes + 112);
		image.m_data = bytes + kHeaderSize;
		image.m_end = bytes + size;
		image.m_height = AtLeast1(Read32(bytes + 12));
		image.m_width = AtLeast1(Read32(bytes + 16));
		image.m_depth = (flags & kFlagDepth) != 0 || (caps2 & kCaps2Volume) != 0 ? AtLeast1(Read32(bytes + 24)) : 1;
		image.m_levels = (flags & kFlagMipMapCount) != 0 ? AtLeast1(Read32(bytes + 28)) : 1;
		image.m_faces = (caps2 & kCaps2CubeMap) != 0 ? (caps2 & kCaps2CubeFaces) >> 10 : 0;
		image.m_fileFormat = FileFormat(bytes + 76);
		if (image.m_fileFormat == D3DFMT_UNKNOWN)
		{
			return D3DERR_NOTAVAILABLE;
		}
		// a format the device cannot sample: the nearest 32-bit one
		image.m_format = image.m_fileFormat;
		if (!CanSample(device, type, image.m_format))
		{
			if (image.m_format == D3DFMT_R8G8B8 || image.m_format == D3DFMT_X8B8G8R8)
			{
				image.m_format = D3DFMT_X8R8G8B8;
			}
			else if (image.m_format == D3DFMT_A8B8G8R8)
			{
				image.m_format = D3DFMT_A8R8G8B8;
			}
			else
			{
				return D3DERR_NOTAVAILABLE;
			}
		}
		return S_OK;
	}

	// a row of pixels from the file's format to the texture's
	void ConvertRow(unsigned char* to, const unsigned char* from, unsigned int pixels, D3DFORMAT fromFormat)
	{
		for (unsigned int x = 0; x < pixels; ++x)
		{
			if (fromFormat == D3DFMT_R8G8B8)
			{
				to[0] = from[0];
				to[1] = from[1];
				to[2] = from[2];
				to[3] = 0xFF;
				from += 3;
			}
			else
			{
				to[0] = from[2];
				to[1] = from[1];
				to[2] = from[0];
				to[3] = fromFormat == D3DFMT_A8B8G8R8 ? from[3] : 0xFF;
				from += 4;
			}
			to += 4;
		}
	}

	// a file level (one slice) into a locked one: the image in the top left corner, the rest zero (transparent black)
	void FillSlice(unsigned char* to, unsigned int pitch, unsigned int width, unsigned int height, const unsigned char* from,
		unsigned int fromWidth, unsigned int fromHeight, const DdsImage& image)
	{
		const unsigned int rowBytes = RowBytes(image.m_format, width);
		const unsigned int rows = Rows(image.m_format, height);
		const unsigned int fromRowBytes = RowBytes(image.m_fileFormat, fromWidth);
		const unsigned int fromRows = Rows(image.m_fileFormat, fromHeight);
		const unsigned int copyRows = rows < fromRows ? rows : fromRows;
		const bool converted = image.m_format != image.m_fileFormat;
		const unsigned int copyWidth = width < fromWidth ? width : fromWidth;
		const unsigned int copyBytes = converted ? 0 : (rowBytes < fromRowBytes ? rowBytes : fromRowBytes);
		for (unsigned int row = 0; row < rows; ++row)
		{
			unsigned char* const line = to + row * pitch;
			if (row < copyRows)
			{
				const unsigned char* const fromLine = from + row * fromRowBytes;
				unsigned int done;
				if (converted)
				{
					ConvertRow(line, fromLine, copyWidth, image.m_fileFormat);
					done = copyWidth * 4;
				}
				else
				{
					memcpy(line, fromLine, copyBytes);
					done = copyBytes;
				}
				memset(line + done, 0, rowBytes - done);
			}
			else
			{
				memset(line, 0, rowBytes);
			}
		}
	}

	// the texture's levels: of one face, from the file's level "first"
	HRESULT Fill2D(IDirect3DTexture9* texture, IDirect3DCubeTexture9* cube, unsigned int face, const DdsImage& image, const unsigned char* from,
		unsigned int first, unsigned int levels)
	{
		for (unsigned int level = 0; level < levels; ++level)
		{
			const unsigned int fileLevel = first + level;
			if (from + FileLevelSize(image, fileLevel) > image.m_end)
			{
				return kInvalidData;
			}
			D3DSURFACE_DESC desc;
			D3DLOCKED_RECT locked;
			HRESULT result;
			if (texture != 0)
			{
				texture->GetLevelDesc(level, &desc);
				result = texture->LockRect(level, &locked, 0, 0);
			}
			else
			{
				cube->GetLevelDesc(level, &desc);
				result = cube->LockRect(static_cast<D3DCUBEMAP_FACES>(face), level, &locked, 0, 0);
			}
			if (FAILED(result))
			{
				return result;
			}
			FillSlice(static_cast<unsigned char*>(locked.pBits), locked.Pitch, desc.Width, desc.Height, from, AtLeast1(image.m_width >> fileLevel),
				AtLeast1(image.m_height >> fileLevel), image);
			if (texture != 0)
			{
				texture->UnlockRect(level);
			}
			else
			{
				cube->UnlockRect(static_cast<D3DCUBEMAP_FACES>(face), level);
			}
			from += FileLevelSize(image, fileLevel);
		}
		return S_OK;
	}

	HRESULT Make2D(IDirect3DDevice9* device, const DdsImage& image, unsigned int levels, unsigned int skip, D3DPOOL pool, IDirect3DTexture9** made)
	{
		*made = 0;
		if (skip >= image.m_levels)
		{
			skip = image.m_levels - 1;
		}
		const unsigned int width = RoundUpToPowerOf2(AtLeast1(image.m_width >> skip));
		const unsigned int height = RoundUpToPowerOf2(AtLeast1(image.m_height >> skip));
		if (levels > image.m_levels - skip)
		{
			levels = image.m_levels - skip;
		}
		const unsigned int most = MostLevels(width, height, 1);
		levels = AtLeast1(levels < most ? levels : most);
		const unsigned char* from = image.m_data;
		for (unsigned int level = 0; level < skip; ++level)
		{
			from += FileLevelSize(image, level);
		}
		IDirect3DTexture9* fill = 0;
		HRESULT result = device->CreateTexture(width, height, levels, 0, image.m_format, pool == D3DPOOL_DEFAULT ? D3DPOOL_SYSTEMMEM : pool, &fill, 0);
		if (FAILED(result))
		{
			return result;
		}
		result = Fill2D(fill, 0, 0, image, from, skip, levels);
		if (SUCCEEDED(result) && pool == D3DPOOL_DEFAULT)
		{
			IDirect3DTexture9* texture = 0;
			result = device->CreateTexture(width, height, levels, 0, image.m_format, pool, &texture, 0);
			if (SUCCEEDED(result))
			{
				result = device->UpdateTexture(fill, texture);
				fill->Release();
				fill = texture;
			}
		}
		if (FAILED(result))
		{
			fill->Release();
			return result;
		}
		*made = fill;
		return S_OK;
	}

	HRESULT MakeCube(IDirect3DDevice9* device, const DdsImage& image, unsigned int levels, D3DPOOL pool, IDirect3DCubeTexture9** made)
	{
		*made = 0;
		const unsigned int edge = RoundUpToPowerOf2(image.m_width > image.m_height ? image.m_width : image.m_height);
		if (levels > image.m_levels)
		{
			levels = image.m_levels;
		}
		const unsigned int most = MostLevels(edge, edge, 1);
		levels = AtLeast1(levels < most ? levels : most);
		IDirect3DCubeTexture9* fill = 0;
		HRESULT result = device->CreateCubeTexture(edge, levels, 0, image.m_format, pool == D3DPOOL_DEFAULT ? D3DPOOL_SYSTEMMEM : pool, &fill, 0);
		if (FAILED(result))
		{
			return result;
		}
		unsigned int faceBytes = 0;
		for (unsigned int level = 0; level < image.m_levels; ++level)
		{
			faceBytes += FileLevelSize(image, level);
		}
		// each face in the file has all the file's levels; a face the file does not have is left transparent black
		const unsigned char* from = image.m_data;
		for (unsigned int face = 0; face < 6 && SUCCEEDED(result); ++face)
		{
			if (image.m_faces == 0 || (image.m_faces & (1u << face)) != 0)
			{
				result = Fill2D(0, fill, face, image, from, 0, levels);
				from += faceBytes;
			}
			else
			{
				for (unsigned int level = 0; level < levels && SUCCEEDED(result); ++level)
				{
					D3DSURFACE_DESC desc;
					D3DLOCKED_RECT locked;
					fill->GetLevelDesc(level, &desc);
					result = fill->LockRect(static_cast<D3DCUBEMAP_FACES>(face), level, &locked, 0, 0);
					if (SUCCEEDED(result))
					{
						for (unsigned int row = 0; row < Rows(image.m_format, desc.Height); ++row)
						{
							memset(static_cast<unsigned char*>(locked.pBits) + row * locked.Pitch, 0, RowBytes(image.m_format, desc.Width));
						}
						fill->UnlockRect(static_cast<D3DCUBEMAP_FACES>(face), level);
					}
				}
			}
		}
		if (SUCCEEDED(result) && pool == D3DPOOL_DEFAULT)
		{
			IDirect3DCubeTexture9* texture = 0;
			result = device->CreateCubeTexture(edge, levels, 0, image.m_format, pool, &texture, 0);
			if (SUCCEEDED(result))
			{
				result = device->UpdateTexture(fill, texture);
				fill->Release();
				fill = texture;
			}
		}
		if (FAILED(result))
		{
			fill->Release();
			return result;
		}
		*made = fill;
		return S_OK;
	}

	HRESULT MakeVolume(IDirect3DDevice9* device, const DdsImage& image, unsigned int levels, D3DPOOL pool, IDirect3DVolumeTexture9** made)
	{
		*made = 0;
		const unsigned int width = RoundUpToPowerOf2(image.m_width);
		const unsigned int height = RoundUpToPowerOf2(image.m_height);
		const unsigned int depth = RoundUpToPowerOf2(image.m_depth);
		if (levels > image.m_levels)
		{
			levels = image.m_levels;
		}
		const unsigned int most = MostLevels(width, height, depth);
		levels = AtLeast1(levels < most ? levels : most);
		IDirect3DVolumeTexture9* fill = 0;
		HRESULT result = device->CreateVolumeTexture(width, height, depth, levels, 0, image.m_format, pool == D3DPOOL_DEFAULT ? D3DPOOL_SYSTEMMEM : pool,
			&fill, 0);
		if (FAILED(result))
		{
			return result;
		}
		const unsigned char* from = image.m_data;
		for (unsigned int level = 0; level < levels && SUCCEEDED(result); ++level)
		{
			const unsigned int fileSize = FileLevelSize(image, level);
			if (from + fileSize > image.m_end)
			{
				result = kInvalidData;
				break;
			}
			D3DVOLUME_DESC desc;
			D3DLOCKED_BOX locked;
			fill->GetLevelDesc(level, &desc);
			result = fill->LockBox(level, &locked, 0, 0);
			if (FAILED(result))
			{
				break;
			}
			const unsigned int fromWidth = AtLeast1(image.m_width >> level);
			const unsigned int fromHeight = AtLeast1(image.m_height >> level);
			const unsigned int fromDepth = AtLeast1(image.m_depth >> level);
			const unsigned int sliceBytes = fileSize / fromDepth;
			for (unsigned int slice = 0; slice < desc.Depth; ++slice)
			{
				unsigned char* const to = static_cast<unsigned char*>(locked.pBits) + slice * locked.SlicePitch;
				if (slice < fromDepth)
				{
					FillSlice(to, locked.RowPitch, desc.Width, desc.Height, from + slice * sliceBytes, fromWidth, fromHeight, image);
				}
				else
				{
					for (unsigned int row = 0; row < Rows(image.m_format, desc.Height); ++row)
					{
						memset(to + row * locked.RowPitch, 0, RowBytes(image.m_format, desc.Width));
					}
				}
			}
			fill->UnlockBox(level);
			from += fileSize;
		}
		if (SUCCEEDED(result) && pool == D3DPOOL_DEFAULT)
		{
			IDirect3DVolumeTexture9* texture = 0;
			result = device->CreateVolumeTexture(width, height, depth, levels, 0, image.m_format, pool, &texture, 0);
			if (SUCCEEDED(result))
			{
				result = device->UpdateTexture(fill, texture);
				fill->Release();
				fill = texture;
			}
		}
		if (FAILED(result))
		{
			fill->Release();
			return result;
		}
		*made = fill;
		return S_OK;
	}

	// SART_TEXCHECK: each texture made again in system memory by D3DX and by this, compared, the result listed
	typedef HRESULT(WINAPI* D3DXCreateTextureFunction)(IDirect3DDevice9*, const void*, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD,
		DWORD, D3DCOLOR, void*, void*, IDirect3DTexture9**);
	typedef HRESULT(WINAPI* D3DXCreateCubeFunction)(IDirect3DDevice9*, const void*, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
		D3DCOLOR, void*, void*, IDirect3DCubeTexture9**);
	typedef HRESULT(WINAPI* D3DXCreateVolumeFunction)(IDirect3DDevice9*, const void*, UINT, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL,
		DWORD, DWORD, D3DCOLOR, void*, void*, IDirect3DVolumeTexture9**);
	const UINT kD3DXDefault = 0xFFFFFFFFu;
	const DWORD kD3DXFilterNone = 1;

	struct TexCheck
	{
		FILE* m_file;
		D3DXCreateTextureFunction m_create;
		D3DXCreateCubeFunction m_createCube;
		D3DXCreateVolumeFunction m_createVolume;
	};
	volatile LONG g_SlDdsTexture_checkState = 0;  // 0 not read yet, 1 reading, 2 read
	volatile LONG g_SlDdsTexture_checkLock = 0;
	TexCheck g_SlDdsTexture_check = { 0, 0, 0, 0 };
	// the levels under 4 pixels a side of a block format: D3DX decodes and encodes their blocks again (its encoder's
	// result), so they are compared by their pixels (those in the level); the largest difference of a channel, and the
	// blocks it was in
	unsigned int g_SlDdsTexture_nearest;
	char g_SlDdsTexture_nearNote[160];

	// the check, when SART_TEXCHECK names a file (0 otherwise); its lock is held when it is returned
	TexCheck* BeginCheck()
	{
		if (g_SlDdsTexture_checkState != 2)
		{
			if (InterlockedCompareExchange(&g_SlDdsTexture_checkState, 1, 0) == 0)
			{
				const char* const path = getenv("SART_TEXCHECK");
				if (path != 0 && path[0] != 0 && (g_SlDdsTexture_check.m_file = _fsopen(path, "a", _SH_DENYNO)) != 0)
				{
					const HMODULE d3dx = LoadLibraryA("d3dx9_43.dll");
					if (d3dx != 0)
					{
						g_SlDdsTexture_check.m_create = reinterpret_cast<D3DXCreateTextureFunction>(GetProcAddress(d3dx, "D3DXCreateTextureFromFileInMemoryEx"));
						g_SlDdsTexture_check.m_createCube = reinterpret_cast<D3DXCreateCubeFunction>(GetProcAddress(d3dx, "D3DXCreateCubeTextureFromFileInMemoryEx"));
						g_SlDdsTexture_check.m_createVolume = reinterpret_cast<D3DXCreateVolumeFunction>(GetProcAddress(d3dx, "D3DXCreateVolumeTextureFromFileInMemoryEx"));
					}
					if (g_SlDdsTexture_check.m_create == 0 || g_SlDdsTexture_check.m_createCube == 0 || g_SlDdsTexture_check.m_createVolume == 0)
					{
						fprintf(g_SlDdsTexture_check.m_file, "NOD3DX d3dx9_43.dll not found: nothing compared\n");
						fflush(g_SlDdsTexture_check.m_file);
					}
				}
				InterlockedExchange(&g_SlDdsTexture_checkState, 2);
			}
			while (g_SlDdsTexture_checkState != 2)
			{
				Sleep(0);
			}
		}
		if (g_SlDdsTexture_check.m_file == 0 || g_SlDdsTexture_check.m_create == 0)
		{
			return 0;
		}
		while (InterlockedExchange(&g_SlDdsTexture_checkLock, 1) != 0)
		{
			Sleep(0);
		}
		g_SlDdsTexture_nearest = 0;
		g_SlDdsTexture_nearNote[0] = 0;
		return &g_SlDdsTexture_check;
	}

	void EndCheck()
	{
		fflush(g_SlDdsTexture_check.m_file);
		InterlockedExchange(&g_SlDdsTexture_checkLock, 0);
	}

	void FormatName(D3DFORMAT format, char (&name)[16])
	{
		const unsigned int value = static_cast<unsigned int>(format);
		if (value > 255)
		{
			sprintf_s(name, "%c%c%c%c", static_cast<char>(value), static_cast<char>(value >> 8), static_cast<char>(value >> 16), static_cast<char>(value >> 24));
		}
		else
		{
			sprintf_s(name, "%u", value);
		}
	}

	// a level's bytes compared row by row (the pitch's padding left out); the first difference described
	bool SameRows(const unsigned char* a, unsigned int pitchA, const unsigned char* b, unsigned int pitchB, unsigned int rowBytes, unsigned int rows,
		char* difference, size_t differenceSize, const char* where)
	{
		for (unsigned int row = 0; row < rows; ++row)
		{
			const unsigned char* const lineA = a + row * pitchA;
			const unsigned char* const lineB = b + row * pitchB;
			if (memcmp(lineA, lineB, rowBytes) != 0)
			{
				unsigned int x = 0;
				while (lineA[x] == lineB[x])
				{
					++x;
				}
				sprintf_s(difference, differenceSize, "%s row %u byte %u: d3dx %02X, ours %02X", where, row, x, lineB[x], lineA[x]);
				return false;
			}
		}
		return true;
	}

	// a 4x4 block's pixels as red, green, blue, alpha
	void DecodeBlock(D3DFORMAT format, const unsigned char* block, unsigned char (&pixels)[16][4])
	{
		unsigned int alphas[16];
		const unsigned char* colourBlock = block;
		for (unsigned int i = 0; i < 16; ++i)
		{
			alphas[i] = 255;
		}
		if (format == D3DFMT_DXT2 || format == D3DFMT_DXT3)
		{
			for (unsigned int i = 0; i < 16; ++i)
			{
				alphas[i] = ((block[i / 2] >> (i % 2 * 4)) & 0xF) * 17;
			}
			colourBlock = block + 8;
		}
		else if (format == D3DFMT_DXT4 || format == D3DFMT_DXT5)
		{
			unsigned int table[8] = { block[0], block[1] };
			for (unsigned int i = 2; i < 8; ++i)
			{
				table[i] = block[0] > block[1] ? ((8 - i) * block[0] + (i - 1) * block[1]) / 7 : (i < 6 ? ((6 - i) * block[0] + (i - 1) * block[1]) / 5 : (i == 6 ? 0 : 255));
			}
			unsigned long long bits = 0;
			for (unsigned int i = 0; i < 6; ++i)
			{
				bits |= static_cast<unsigned long long>(block[2 + i]) << (8 * i);
			}
			for (unsigned int i = 0; i < 16; ++i)
			{
				alphas[i] = table[(bits >> (3 * i)) & 7];
			}
			colourBlock = block + 8;
		}
		const unsigned int c0 = colourBlock[0] | colourBlock[1] << 8;
		const unsigned int c1 = colourBlock[2] | colourBlock[3] << 8;
		unsigned int colours[4][4];
		for (unsigned int i = 0; i < 2; ++i)
		{
			const unsigned int c = i == 0 ? c0 : c1;
			colours[i][0] = (c >> 11) * 255 / 31;
			colours[i][1] = (c >> 5 & 63) * 255 / 63;
			colours[i][2] = (c & 31) * 255 / 31;
			colours[i][3] = 255;
		}
		const bool four = c0 > c1 || format != D3DFMT_DXT1;
		for (unsigned int channel = 0; channel < 4; ++channel)
		{
			colours[2][channel] = four ? (2 * colours[0][channel] + colours[1][channel]) / 3 : (colours[0][channel] + colours[1][channel]) / 2;
			colours[3][channel] = four ? (colours[0][channel] + 2 * colours[1][channel]) / 3 : 0;
		}
		const unsigned int indices = colourBlock[4] | colourBlock[5] << 8 | colourBlock[6] << 16 | static_cast<unsigned int>(colourBlock[7]) << 24;
		for (unsigned int i = 0; i < 16; ++i)
		{
			const unsigned int* const colour = colours[(indices >> (2 * i)) & 3];
			pixels[i][0] = static_cast<unsigned char>(colour[0]);
			pixels[i][1] = static_cast<unsigned char>(colour[1]);
			pixels[i][2] = static_cast<unsigned char>(colour[2]);
			pixels[i][3] = static_cast<unsigned char>(format == D3DFMT_DXT1 ? colour[3] : alphas[i]);
		}
	}

	unsigned int BlockPixelDifference(D3DFORMAT format, const unsigned char* a, unsigned int pitchA, const unsigned char* b, unsigned int pitchB,
		unsigned int width, unsigned int height)
	{
		unsigned int largest = 0;
		for (unsigned int y = 0; y < height; y += 4)
		{
			for (unsigned int x = 0; x < width; x += 4)
			{
				const unsigned int offset = x / 4 * FormatSize(format);
				unsigned char pixelsA[16][4], pixelsB[16][4];
				DecodeBlock(format, a + y / 4 * pitchA + offset, pixelsA);
				DecodeBlock(format, b + y / 4 * pitchB + offset, pixelsB);
				for (unsigned int i = 0; i < 16; ++i)
				{
					if (x + i % 4 >= width || y + i / 4 >= height)
					{
						continue;
					}
					for (unsigned int channel = 0; channel < 4; ++channel)
					{
						const int difference = abs(pixelsA[i][channel] - pixelsB[i][channel]);
						largest = static_cast<unsigned int>(difference) > largest ? static_cast<unsigned int>(difference) : largest;
					}
				}
			}
		}
		return largest;
	}

	bool SameSurface(IDirect3DSurface9* ours, IDirect3DSurface9* d3dx, char* difference, size_t differenceSize, const char* where)
	{
		D3DSURFACE_DESC descA, descB;
		ours->GetDesc(&descA);
		d3dx->GetDesc(&descB);
		if (descA.Format != descB.Format || descA.Width != descB.Width || descA.Height != descB.Height)
		{
			char formatA[16], formatB[16];
			FormatName(descA.Format, formatA);
			FormatName(descB.Format, formatB);
			sprintf_s(difference, differenceSize, "%s: d3dx %s %ux%u, ours %s %ux%u", where, formatB, descB.Width, descB.Height, formatA, descA.Width,
				descA.Height);
			return false;
		}
		D3DLOCKED_RECT lockedA, lockedB;
		if (FAILED(ours->LockRect(&lockedA, 0, D3DLOCK_READONLY)))
		{
			sprintf_s(difference, differenceSize, "%s: ours not locked", where);
			return false;
		}
		if (FAILED(d3dx->LockRect(&lockedB, 0, D3DLOCK_READONLY)))
		{
			ours->UnlockRect();
			sprintf_s(difference, differenceSize, "%s: d3dx not locked", where);
			return false;
		}
		const unsigned char* const bitsA = static_cast<const unsigned char*>(lockedA.pBits);
		const unsigned char* const bitsB = static_cast<const unsigned char*>(lockedB.pBits);
		bool same = SameRows(bitsA, lockedA.Pitch, bitsB, lockedB.Pitch, RowBytes(descA.Format, descA.Width), Rows(descA.Format, descA.Height),
			difference, differenceSize, where);
		if (!same && IsBlockFormat(descA.Format) && descA.Format != kFormatAti1 && descA.Format != kFormatAti2 && (descA.Width < 4 || descA.Height < 4))
		{
			const unsigned int pixelDifference = BlockPixelDifference(descA.Format, bitsA, lockedA.Pitch, bitsB, lockedB.Pitch, descA.Width, descA.Height);
			if (pixelDifference > g_SlDdsTexture_nearest)
			{
				g_SlDdsTexture_nearest = pixelDifference;
				const unsigned int blockBytes = FormatSize(descA.Format);
				char hexA[40] = "", hexB[40] = "";
				for (unsigned int i = 0; i < blockBytes; ++i)
				{
					sprintf_s(hexA + 2 * i, sizeof(hexA) - 2 * i, "%02X", bitsA[i]);
					sprintf_s(hexB + 2 * i, sizeof(hexB) - 2 * i, "%02X", bitsB[i]);
				}
				sprintf_s(g_SlDdsTexture_nearNote, "%s %ux%u: d3dx %s, ours %s", where, descA.Width, descA.Height, hexB, hexA);
			}
			same = true;
		}
		ours->UnlockRect();
		d3dx->UnlockRect();
		return same;
	}

	void ListCheck(TexCheck* check, const char* kind, const DdsImage& image, unsigned int levels, unsigned int skip, HRESULT ours, HRESULT d3dx,
		bool same, const char* difference, const char* name)
	{
		char fileFormat[16], format[16];
		FormatName(image.m_fileFormat, fileFormat);
		FormatName(image.m_format, format);
		// "near<n>": the same but for the small block levels, whose pixels differ by n (of 255) at most
		char nearVerdict[16];
		sprintf_s(nearVerdict, "near%u", g_SlDdsTexture_nearest);
		const bool close = same && g_SlDdsTexture_nearest != 0;
		const char* const verdict = FAILED(d3dx) ? (FAILED(ours) ? "BOTHFAIL" : "D3DXFAIL") : (FAILED(ours) ? "OURSFAIL" : (close ? nearVerdict : (same ? "ok" : "DIFF")));
		fprintf(check->m_file, "%s %s %s>%s %ux%ux%u levels %u/%u skip %u %s%s%s\n", verdict, kind, fileFormat, format, image.m_width, image.m_height,
			image.m_depth, levels, image.m_levels, skip, name != 0 ? name : "?", same && !close ? "" : " | ", same ? (close ? g_SlDdsTexture_nearNote : "") : difference);
	}

	void Check2D(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, unsigned int skip, const DdsImage& image,
		const char* name)
	{
		TexCheck* const check = BeginCheck();
		if (check == 0)
		{
			return;
		}
		IDirect3DTexture9* ours = 0;
		IDirect3DTexture9* d3dx = 0;
		const HRESULT oursResult = Make2D(device, image, levels, skip, D3DPOOL_SYSTEMMEM, &ours);
		const HRESULT d3dxResult = check->m_create(device, file, size, kD3DXDefault, kD3DXDefault, levels, 0, D3DFMT_UNKNOWN, D3DPOOL_SYSTEMMEM,
			kD3DXFilterNone, skip != 0 ? ((skip & 0x1F) << 26) | kD3DXFilterNone : kD3DXFilterNone, 0, 0, 0, &d3dx);
		char difference[160] = "";
		bool same = SUCCEEDED(oursResult) && SUCCEEDED(d3dxResult);
		if (same && ours->GetLevelCount() != d3dx->GetLevelCount())
		{
			sprintf_s(difference, "levels: d3dx %u, ours %u", d3dx->GetLevelCount(), ours->GetLevelCount());
			same = false;
		}
		for (unsigned int level = 0; same && level < ours->GetLevelCount(); ++level)
		{
			IDirect3DSurface9* a = 0;
			IDirect3DSurface9* b = 0;
			ours->GetSurfaceLevel(level, &a);
			d3dx->GetSurfaceLevel(level, &b);
			char where[32];
			sprintf_s(where, "level %u", level);
			same = SameSurface(a, b, difference, sizeof(difference), where);
			a->Release();
			b->Release();
		}
		ListCheck(check, "2d", image, levels, skip, oursResult, d3dxResult, same, difference, name);
		if (ours != 0)
		{
			ours->Release();
		}
		if (d3dx != 0)
		{
			d3dx->Release();
		}
		EndCheck();
	}

	void CheckCube(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, const DdsImage& image, const char* name)
	{
		TexCheck* const check = BeginCheck();
		if (check == 0)
		{
			return;
		}
		IDirect3DCubeTexture9* ours = 0;
		IDirect3DCubeTexture9* d3dx = 0;
		const HRESULT oursResult = MakeCube(device, image, levels, D3DPOOL_SYSTEMMEM, &ours);
		const HRESULT d3dxResult = check->m_createCube(device, file, size, kD3DXDefault, levels, 0, D3DFMT_UNKNOWN, D3DPOOL_SYSTEMMEM, kD3DXFilterNone,
			kD3DXFilterNone, 0, 0, 0, &d3dx);
		char difference[160] = "";
		bool same = SUCCEEDED(oursResult) && SUCCEEDED(d3dxResult);
		if (same && ours->GetLevelCount() != d3dx->GetLevelCount())
		{
			sprintf_s(difference, "levels: d3dx %u, ours %u", d3dx->GetLevelCount(), ours->GetLevelCount());
			same = false;
		}
		for (unsigned int face = 0; same && face < 6; ++face)
		{
			for (unsigned int level = 0; same && level < ours->GetLevelCount(); ++level)
			{
				IDirect3DSurface9* a = 0;
				IDirect3DSurface9* b = 0;
				ours->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(face), level, &a);
				d3dx->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(face), level, &b);
				char where[32];
				sprintf_s(where, "face %u level %u", face, level);
				same = SameSurface(a, b, difference, sizeof(difference), where);
				a->Release();
				b->Release();
			}
		}
		ListCheck(check, "cube", image, levels, 0, oursResult, d3dxResult, same, difference, name);
		if (ours != 0)
		{
			ours->Release();
		}
		if (d3dx != 0)
		{
			d3dx->Release();
		}
		EndCheck();
	}

	void CheckVolume(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, const DdsImage& image, const char* name)
	{
		TexCheck* const check = BeginCheck();
		if (check == 0)
		{
			return;
		}
		IDirect3DVolumeTexture9* ours = 0;
		IDirect3DVolumeTexture9* d3dx = 0;
		const HRESULT oursResult = MakeVolume(device, image, levels, D3DPOOL_SYSTEMMEM, &ours);
		const HRESULT d3dxResult = check->m_createVolume(device, file, size, kD3DXDefault, kD3DXDefault, kD3DXDefault, levels, 0, D3DFMT_UNKNOWN,
			D3DPOOL_SYSTEMMEM, kD3DXFilterNone, kD3DXFilterNone, 0, 0, 0, &d3dx);
		char difference[160] = "";
		bool same = SUCCEEDED(oursResult) && SUCCEEDED(d3dxResult);
		if (same && ours->GetLevelCount() != d3dx->GetLevelCount())
		{
			sprintf_s(difference, "levels: d3dx %u, ours %u", d3dx->GetLevelCount(), ours->GetLevelCount());
			same = false;
		}
		for (unsigned int level = 0; same && level < ours->GetLevelCount(); ++level)
		{
			D3DVOLUME_DESC descA, descB;
			ours->GetLevelDesc(level, &descA);
			d3dx->GetLevelDesc(level, &descB);
			if (descA.Format != descB.Format || descA.Width != descB.Width || descA.Height != descB.Height || descA.Depth != descB.Depth)
			{
				sprintf_s(difference, "level %u: d3dx %ux%ux%u, ours %ux%ux%u (or the format)", level, descB.Width, descB.Height, descB.Depth, descA.Width,
					descA.Height, descA.Depth);
				same = false;
				break;
			}
			D3DLOCKED_BOX a, b;
			if (FAILED(ours->LockBox(level, &a, 0, D3DLOCK_READONLY)))
			{
				same = false;
				break;
			}
			if (FAILED(d3dx->LockBox(level, &b, 0, D3DLOCK_READONLY)))
			{
				ours->UnlockBox(level);
				same = false;
				break;
			}
			for (unsigned int slice = 0; same && slice < descA.Depth; ++slice)
			{
				char where[32];
				sprintf_s(where, "level %u slice %u", level, slice);
				same = SameRows(static_cast<const unsigned char*>(a.pBits) + slice * a.SlicePitch, a.RowPitch,
					static_cast<const unsigned char*>(b.pBits) + slice * b.SlicePitch, b.RowPitch, RowBytes(descA.Format, descA.Width),
					Rows(descA.Format, descA.Height), difference, sizeof(difference), where);
			}
			ours->UnlockBox(level);
			d3dx->UnlockBox(level);
		}
		ListCheck(check, "volume", image, levels, 0, oursResult, d3dxResult, same, difference, name);
		if (ours != 0)
		{
			ours->Release();
		}
		if (d3dx != 0)
		{
			d3dx->Release();
		}
		EndCheck();
	}
}

HRESULT SlDdsTexture_Create(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, unsigned int skip, D3DPOOL pool,
	const char* name, IDirect3DTexture9** texture)
{
	*texture = 0;
	DdsImage image;
	const HRESULT result = ReadDds(device, file, size, D3DRTYPE_TEXTURE, image);
	if (FAILED(result))
	{
		return result;
	}
	Check2D(device, file, size, levels, skip, image, name);
	return Make2D(device, image, levels, skip, pool, texture);
}

HRESULT SlDdsTexture_CreateVolume(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, D3DPOOL pool, const char* name,
	IDirect3DVolumeTexture9** texture)
{
	*texture = 0;
	DdsImage image;
	const HRESULT result = ReadDds(device, file, size, D3DRTYPE_VOLUMETEXTURE, image);
	if (FAILED(result))
	{
		return result;
	}
	CheckVolume(device, file, size, levels, image, name);
	return MakeVolume(device, image, levels, pool, texture);
}

HRESULT SlDdsTexture_CreateCube(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, D3DPOOL pool, const char* name,
	IDirect3DCubeTexture9** texture)
{
	*texture = 0;
	DdsImage image;
	const HRESULT result = ReadDds(device, file, size, D3DRTYPE_CUBETEXTURE, image);
	if (FAILED(result))
	{
		return result;
	}
	CheckCube(device, file, size, levels, image, name);
	return MakeCube(device, image, levels, pool, texture);
}

namespace
{
	// a surface's bytes to read: the surface itself, or, when it cannot be locked (a render target in the default
	// pool), a copy in system memory
	class SurfaceReader
	{
	public:
		SurfaceReader(IDirect3DDevice9* device, IDirect3DSurface9* surface) : m_surface(surface), m_copy(0), m_locked(false)
		{
			m_bits = 0;
			m_pitch = 0;
			surface->GetDesc(&m_desc);
			D3DLOCKED_RECT locked;
			if (SUCCEEDED(surface->LockRect(&locked, 0, D3DLOCK_READONLY)))
			{
				m_locked = true;
			}
			else if (SUCCEEDED(device->CreateOffscreenPlainSurface(m_desc.Width, m_desc.Height, m_desc.Format, D3DPOOL_SYSTEMMEM, &m_copy, 0)) &&
				SUCCEEDED(device->GetRenderTargetData(surface, m_copy)) && SUCCEEDED(m_copy->LockRect(&locked, 0, D3DLOCK_READONLY)))
			{
				m_locked = true;
			}
			if (m_locked)
			{
				m_bits = static_cast<const unsigned char*>(locked.pBits);
				m_pitch = locked.Pitch;
			}
		}

		~SurfaceReader()
		{
			if (m_locked)
			{
				(m_copy != 0 ? m_copy : m_surface)->UnlockRect();
			}
			if (m_copy != 0)
			{
				m_copy->Release();
			}
		}

		D3DSURFACE_DESC m_desc;
		const unsigned char* m_bits;  // 0 when it cannot be read
		int m_pitch;

	private:
		SurfaceReader(const SurfaceReader&);
		SurfaceReader& operator=(const SurfaceReader&);
		IDirect3DSurface9* m_surface;
		IDirect3DSurface9* m_copy;
		bool m_locked;
	};

	inline void Put32(unsigned char* bytes, unsigned int value)
	{
		memcpy(bytes, &value, 4);
	}

	inline void PutBig32(unsigned char* bytes, unsigned int value)
	{
		bytes[0] = static_cast<unsigned char>(value >> 24);
		bytes[1] = static_cast<unsigned char>(value >> 16);
		bytes[2] = static_cast<unsigned char>(value >> 8);
		bytes[3] = static_cast<unsigned char>(value);
	}

	// the DDS header for a texture (the magic included); false for a format it cannot describe
	bool DdsHeader(unsigned char (&header)[kHeaderSize], D3DFORMAT format, unsigned int width, unsigned int height, unsigned int levels, bool cube)
	{
		memset(header, 0, sizeof(header));
		const unsigned int size = FormatSize(format);
		if (size == 0)
		{
			return false;
		}
		unsigned char* const pixelFormat = header + 76;
		Put32(pixelFormat, 32);
		bool found = false;
		for (unsigned int i = 0; i < sizeof(kRgbFormats) / sizeof(kRgbFormats[0]) && !found; ++i)
		{
			const MaskedFormat& entry = kRgbFormats[i];
			if (entry.m_format == format || entry.m_opaque == format)
			{
				const bool alpha = entry.m_format == format && entry.m_alpha != 0;
				Put32(pixelFormat + 4, kPixelRgb | (alpha ? kPixelAlphaPixels : 0));
				Put32(pixelFormat + 12, entry.m_bits);
				Put32(pixelFormat + 16, entry.m_red);
				Put32(pixelFormat + 20, entry.m_green);
				Put32(pixelFormat + 24, entry.m_blue);
				Put32(pixelFormat + 28, alpha ? entry.m_alpha : 0);
				found = true;
			}
		}
		if (!found)
		{
			if (format == D3DFMT_L8 || format == D3DFMT_L16 || format == D3DFMT_A8L8 || format == D3DFMT_A4L4)
			{
				const bool alpha = format == D3DFMT_A8L8 || format == D3DFMT_A4L4;
				Put32(pixelFormat + 4, kPixelLuminance | (alpha ? kPixelAlphaPixels : 0));
				Put32(pixelFormat + 12, size);
				Put32(pixelFormat + 16, format == D3DFMT_L16 ? 0xFFFF : (format == D3DFMT_A4L4 ? 0xF : 0xFF));
				Put32(pixelFormat + 28, format == D3DFMT_A8L8 ? 0xFF00 : (format == D3DFMT_A4L4 ? 0xF0 : 0));
			}
			else if (format == D3DFMT_A8)
			{
				Put32(pixelFormat + 4, kPixelAlpha);
				Put32(pixelFormat + 12, 8);
				Put32(pixelFormat + 28, 0xFF);
			}
			else
			{
				// a block format by its four letters, the others (float, 16-bit, bump) by their Direct3D numbers
				Put32(pixelFormat + 4, kPixelFourCC);
				Put32(pixelFormat + 8, static_cast<unsigned int>(format));
			}
		}
		const bool block = IsBlockFormat(format);
		Put32(header, kDdsMagic);
		Put32(header + 4, 124);
		Put32(header + 8, 0x1 | 0x2 | 0x4 | 0x1000 | (levels > 1 ? kFlagMipMapCount : 0) | (block ? 0x80000 : 0x8));
		Put32(header + 12, height);
		Put32(header + 16, width);
		Put32(header + 20, block ? RowBytes(format, width) * Rows(format, height) : RowBytes(format, width));
		Put32(header + 28, levels);
		Put32(header + 108, 0x1000 | (levels > 1 || cube ? 0x8 : 0) | (levels > 1 ? 0x400000 : 0));
		Put32(header + 112, cube ? kCaps2CubeMap | kCaps2CubeFaces : 0);
		return true;
	}

	bool WriteSurfaceRows(FILE* file, IDirect3DDevice9* device, IDirect3DSurface9* surface)
	{
		SurfaceReader reader(device, surface);
		if (reader.m_bits == 0)
		{
			return false;
		}
		const unsigned int rowBytes = RowBytes(reader.m_desc.Format, reader.m_desc.Width);
		for (unsigned int row = 0; row < Rows(reader.m_desc.Format, reader.m_desc.Height); ++row)
		{
			if (fwrite(reader.m_bits + row * reader.m_pitch, 1, rowBytes, file) != rowBytes)
			{
				return false;
			}
		}
		return true;
	}

	// a surface as 8-bit blue, green, red, alpha pixels, rows top first; false for a format it cannot convert
	bool SurfacePixels(IDirect3DDevice9* device, IDirect3DSurface9* surface, unsigned char*& pixels, unsigned int& width, unsigned int& height,
		bool& alpha)
	{
		SurfaceReader reader(device, surface);
		const D3DFORMAT format = reader.m_desc.Format;
		if (reader.m_bits == 0 || (format != D3DFMT_A8R8G8B8 && format != D3DFMT_X8R8G8B8 && format != D3DFMT_L8 && format != D3DFMT_R16F &&
			format != D3DFMT_R32F))
		{
			return false;
		}
		width = reader.m_desc.Width;
		height = reader.m_desc.Height;
		alpha = format == D3DFMT_A8R8G8B8;
		pixels = static_cast<unsigned char*>(malloc(width * height * 4));
		if (pixels == 0)
		{
			return false;
		}
		for (unsigned int y = 0; y < height; ++y)
		{
			const unsigned char* const from = reader.m_bits + y * reader.m_pitch;
			unsigned char* to = pixels + y * width * 4;
			for (unsigned int x = 0; x < width; ++x, to += 4)
			{
				if (format == D3DFMT_A8R8G8B8 || format == D3DFMT_X8R8G8B8)
				{
					memcpy(to, from + x * 4, 4);
					if (!alpha)
					{
						to[3] = 0xFF;
					}
					continue;
				}
				float value;
				if (format == D3DFMT_L8)
				{
					value = from[x] / 255.0f;
				}
				else if (format == D3DFMT_R32F)
				{
					memcpy(&value, from + x * 4, 4);
				}
				else
				{
					// a 16-bit float: sign, 5 exponent bits, 10 fraction bits
					unsigned short half;
					memcpy(&half, from + x * 2, 2);
					const unsigned int exponent = (half >> 10) & 0x1F;
					const unsigned int fraction = half & 0x3FF;
					value = exponent == 0 ? fraction / 16777216.0f : (exponent == 31 ? 65504.0f : ldexpf(1.0f + fraction / 1024.0f, static_cast<int>(exponent) - 15));
					if ((half & 0x8000) != 0)
					{
						value = -value;
					}
				}
				const float clamped = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
				to[0] = to[1] = to[2] = static_cast<unsigned char>(clamped * 255.0f + 0.5f);
				to[3] = 0xFF;
			}
		}
		return true;
	}

	bool WriteBmp(FILE* file, const unsigned char* pixels, unsigned int width, unsigned int height, bool alpha)
	{
		// 32 bits a pixel with alpha, 24 without; rows bottom first, each a multiple of 4 bytes
		const unsigned int bytes = alpha ? 4 : 3;
		const unsigned int rowBytes = (width * bytes + 3) & ~3u;
		unsigned char header[54];
		memset(header, 0, sizeof(header));
		header[0] = 'B';
		header[1] = 'M';
		Put32(header + 2, 54 + rowBytes * height);
		Put32(header + 10, 54);
		Put32(header + 14, 40);
		Put32(header + 18, width);
		Put32(header + 22, height);
		header[26] = 1;
		header[28] = static_cast<unsigned char>(bytes * 8);
		Put32(header + 34, rowBytes * height);
		Put32(header + 38, 2835);  // 72 dots an inch
		Put32(header + 42, 2835);
		if (fwrite(header, 1, sizeof(header), file) != sizeof(header))
		{
			return false;
		}
		unsigned char* const row = static_cast<unsigned char*>(calloc(rowBytes, 1));
		bool written = row != 0;
		for (unsigned int y = height; written && y-- > 0;)
		{
			const unsigned char* from = pixels + y * width * 4;
			for (unsigned int x = 0; x < width; ++x, from += 4)
			{
				memcpy(row + x * bytes, from, bytes);
			}
			written = fwrite(row, 1, rowBytes, file) == rowBytes;
		}
		free(row);
		return written;
	}

	bool WritePngChunk(FILE* file, const char* type, const unsigned char* data, unsigned int size)
	{
		unsigned char head[8];
		PutBig32(head, size);
		memcpy(head + 4, type, 4);
		unsigned long crc = crc32(0, head + 4, 4);
		if (size != 0)
		{
			crc = crc32(crc, data, size);
		}
		unsigned char tail[4];
		PutBig32(tail, static_cast<unsigned int>(crc));
		return fwrite(head, 1, 8, file) == 8 && (size == 0 || fwrite(data, 1, size, file) == size) && fwrite(tail, 1, 4, file) == 4;
	}

	bool WritePng(FILE* file, const unsigned char* pixels, unsigned int width, unsigned int height, bool alpha)
	{
		// 8-bit red, green, blue (and alpha), each row after a filter byte of 0, compressed by zlib
		const unsigned int bytes = alpha ? 4 : 3;
		const unsigned int rowBytes = 1 + width * bytes;
		const uLong rawSize = rowBytes * height;
		unsigned char* const raw = static_cast<unsigned char*>(malloc(rawSize));
		uLong packedSize = compressBound(rawSize);
		unsigned char* const packed = static_cast<unsigned char*>(malloc(packedSize));
		bool written = false;
		if (raw != 0 && packed != 0)
		{
			for (unsigned int y = 0; y < height; ++y)
			{
				unsigned char* to = raw + y * rowBytes;
				*to++ = 0;
				const unsigned char* from = pixels + y * width * 4;
				for (unsigned int x = 0; x < width; ++x, from += 4, to += bytes)
				{
					to[0] = from[2];
					to[1] = from[1];
					to[2] = from[0];
					if (alpha)
					{
						to[3] = from[3];
					}
				}
			}
			if (compress2(packed, &packedSize, raw, rawSize, Z_DEFAULT_COMPRESSION) == Z_OK)
			{
				static const unsigned char kSignature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
				unsigned char header[13];
				PutBig32(header, width);
				PutBig32(header + 4, height);
				header[8] = 8;
				header[9] = alpha ? 6 : 2;
				header[10] = header[11] = header[12] = 0;
				written = fwrite(kSignature, 1, 8, file) == 8 && WritePngChunk(file, "IHDR", header, sizeof(header)) &&
					WritePngChunk(file, "IDAT", packed, static_cast<unsigned int>(packedSize)) && WritePngChunk(file, "IEND", 0, 0);
			}
		}
		free(raw);
		free(packed);
		return written;
	}
}

HRESULT SlDdsTexture_Save(IDirect3DDevice9* device, IDirect3DBaseTexture9* texture, const char* path)
{
	const D3DRESOURCETYPE type = texture->GetType();
	if (type != D3DRTYPE_TEXTURE && type != D3DRTYPE_CUBETEXTURE)
	{
		return D3DERR_NOTAVAILABLE;
	}
	const bool cube = type == D3DRTYPE_CUBETEXTURE;
	const unsigned int levels = texture->GetLevelCount();
	D3DSURFACE_DESC desc;
	if (cube)
	{
		static_cast<IDirect3DCubeTexture9*>(texture)->GetLevelDesc(0, &desc);
	}
	else
	{
		static_cast<IDirect3DTexture9*>(texture)->GetLevelDesc(0, &desc);
	}
	unsigned char header[kHeaderSize];
	if (!DdsHeader(header, desc.Format, desc.Width, desc.Height, levels, cube))
	{
		return D3DERR_NOTAVAILABLE;
	}
	FILE* file = 0;
	if (fopen_s(&file, path, "wb") != 0)
	{
		return E_FAIL;
	}
	bool written = fwrite(header, 1, sizeof(header), file) == sizeof(header);
	for (unsigned int face = 0; written && face < (cube ? 6u : 1u); ++face)
	{
		for (unsigned int level = 0; written && level < levels; ++level)
		{
			IDirect3DSurface9* surface = 0;
			const HRESULT result = cube ? static_cast<IDirect3DCubeTexture9*>(texture)->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(face), level, &surface)
				: static_cast<IDirect3DTexture9*>(texture)->GetSurfaceLevel(level, &surface);
			written = SUCCEEDED(result) && WriteSurfaceRows(file, device, surface);
			if (surface != 0)
			{
				surface->Release();
			}
		}
	}
	written = fclose(file) == 0 && written;
	return written ? S_OK : E_FAIL;
}

HRESULT SlDdsTexture_SaveSurface(IDirect3DDevice9* device, IDirect3DSurface9* surface, const char* path, SlImageFileType type)
{
	if (type == kSlImageFile_Dds)
	{
		D3DSURFACE_DESC desc;
		surface->GetDesc(&desc);
		unsigned char header[kHeaderSize];
		if (!DdsHeader(header, desc.Format, desc.Width, desc.Height, 1, false))
		{
			return D3DERR_NOTAVAILABLE;
		}
		FILE* file = 0;
		if (fopen_s(&file, path, "wb") != 0)
		{
			return E_FAIL;
		}
		bool written = fwrite(header, 1, sizeof(header), file) == sizeof(header) && WriteSurfaceRows(file, device, surface);
		written = fclose(file) == 0 && written;
		return written ? S_OK : E_FAIL;
	}
	unsigned char* pixels = 0;
	unsigned int width = 0, height = 0;
	bool alpha = false;
	if (!SurfacePixels(device, surface, pixels, width, height, alpha))
	{
		free(pixels);
		return D3DERR_NOTAVAILABLE;
	}
	FILE* file = 0;
	bool written = false;
	if (fopen_s(&file, path, "wb") == 0)
	{
		written = type == kSlImageFile_Bmp ? WriteBmp(file, pixels, width, height, alpha) : WritePng(file, pixels, width, height, alpha);
		written = fclose(file) == 0 && written;
	}
	free(pixels);
	return written ? S_OK : E_FAIL;
}

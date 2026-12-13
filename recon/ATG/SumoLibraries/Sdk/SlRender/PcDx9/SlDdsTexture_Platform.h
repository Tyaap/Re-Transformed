#pragma once
// Not in the original game: Direct3D 9 textures made from DDS files in memory, in place of D3DX's
// D3DXCreate*TextureFromFileInMemoryEx (D3DX 9 is only in the DirectX SDK of June 2010; the game asked it for no
// filtering, and the size, format and levels from the file). As D3DX made them: each side rounded up to a power of
// two (the image in the top left corner, the rest transparent black), the file's largest levels left out on request,
// a format the device cannot sample changed to the nearest one it can (24-bit RGB and the BGR orders to 32-bit ARGB).
// A texture in the default pool is filled through one in system memory. One difference: a block-compressed (DXT)
// level under 4 pixels a side keeps the file's blocks, where D3DX decoded them and encoded them again (a little
// lossily: on the game's textures their pixels came out 3 of 255 apart typically, up to 140 in a few).
//
// SART_TEXCHECK (a file name; tests\run_game_tests.ps1 -TexCheck) makes each texture a second time with D3DX
// (d3dx9_43.dll, from the DirectX runtime, loaded only then) and lists whether the two match: "ok" to the byte,
// "near<n>" the same but for those small levels, n the largest difference of their pixels.
#include <d3d9.h>

HRESULT SlDdsTexture_Create(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, unsigned int skip,
	D3DPOOL pool, const char* name, IDirect3DTexture9** texture);
HRESULT SlDdsTexture_CreateVolume(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, D3DPOOL pool,
	const char* name, IDirect3DVolumeTexture9** texture);
HRESULT SlDdsTexture_CreateCube(IDirect3DDevice9* device, const void* file, unsigned int size, unsigned int levels, D3DPOOL pool,
	const char* name, IDirect3DCubeTexture9** texture);

// In place of D3DXSaveTextureToFile and D3DXSaveSurfaceToFile: a texture (all its levels, and faces for a cube map) to
// a DDS file, and a surface to a DDS, BMP or PNG file (BMP and PNG from 32-bit ARGB, and from L8, R16F and R32F as
// grey). A surface that cannot be locked (a render target) is read through a copy in system memory.
enum SlImageFileType
{
	kSlImageFile_Dds,
	kSlImageFile_Bmp,
	kSlImageFile_Png
};
HRESULT SlDdsTexture_Save(IDirect3DDevice9* device, IDirect3DBaseTexture9* texture, const char* path);
HRESULT SlDdsTexture_SaveSurface(IDirect3DDevice9* device, IDirect3DSurface9* surface, const char* path, SlImageFileType type);

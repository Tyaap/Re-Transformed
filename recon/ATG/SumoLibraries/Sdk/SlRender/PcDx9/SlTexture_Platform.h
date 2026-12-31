#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTextureLock.h"
#include "SlDdsFile.h"

struct IDirect3DBaseTexture9;
struct IDirect3DCubeTexture9;
struct IDirect3DSurface9;
struct IDirect3DTexture9;
struct IDirect3DVolumeTexture9;

class SlRenderContext;
class SlTexture;
class SlTextureCreationParams;

class SlTexture_Platform
{
public:
	static void Create(SlRenderContext& context, unsigned int count, SlTextureCreationParams* params, SlResPtr<SlTexture>* textures);
	IDirect3DSurface9* GetSurfaceLevel(SlRenderContext&, unsigned int level, unsigned int face);  // 0x00444A80
	void SetSurface(IDirect3DSurface9* surface);  // 0x00444720
	void GetRenderSize(int* width, int* height);  // 0x00444340
	void Create(SlRenderContext& context, const SlTextureCreationParams* params);  // 0x00444360
	void Lock(SlRenderContext& context, SlTextureLock* lock, unsigned int level, unsigned int face, unsigned int);  // 0x004447E0
	void Unlock(SlRenderContext& context, SlTextureLock* lock, unsigned int level, unsigned int face);  // 0x00444A00
	int SaveToFile(SlRenderContext& context, const char* name);  // 0x00444C60

	SlTexture* m_pOwner; // +0x0
	union
	{
		IDirect3DBaseTexture9* m_pTexture;
		IDirect3DTexture9* m_p2D;
		IDirect3DVolumeTexture9* m_pVolume;
		IDirect3DCubeTexture9* m_pCube;
	}; // +0x4
	IDirect3DSurface9* m_pSurface; // +0x8
	union { IDirect3DSurface9 * m_pSurfaceC; IDirect3DTexture9 * m_pLockCopy; }; // +0xC
	int m_pool; // +0x10
	unsigned int m_usage; // +0x14
	unsigned int m_imageSize; // +0x18
	const SlDdsFile* m_pImage; // +0x1C
};

void SlTexturePlatform_CreateDeviceTexture(SlTexture_Platform* platform, SlRenderContext* context);  // 0x004443D0
void SlTexture_AdoptDeviceTexture(SlTexture* texture, const SlTexture* previous);  // 0x004445A0
void SlRenderDevice_UnregisterResource(void* platform);  // 0x00447770
void SlRenderDevice_RestoreResources(SlRenderContext* context);  // 0x00448060
void SlRenderDevice_LoseResources(SlRenderContext* context);  // 0x004480D0
void SlTexturePlatform_Construct(SlTexture_Platform* platform, SlTexture* owner);

// Not in the original: the mip levels a mip-mapped 2D texture loaded from a file leaves out, its largest first
// (<graphics><texturelevel>: 2 none, 1 one, 0 two; each halves the size). A texture keeps at least
// kSlTexture_DetailMinSize on its shorter side, and its SlTexture keeps the size of the file's image.
extern unsigned int g_SlTexture_Platform_skipMips;
const unsigned int kSlTexture_DetailMinSize = 32;

// Not in the original: a texture the texture level and anisotropy settings apply to, a mip-mapped image from a file
// at least kSlTexture_DetailMinSize on each side (so not a lookup table or ramp, such as the 256x1 colour grading,
// whose texels must stay as they are)
inline bool SlTexture_IsDetailImage(const SlDdsFile* image)
{
	return image != 0 && image->m_mipMapCount > 1 && image->m_depth < 2 && image->m_width >= kSlTexture_DetailMinSize
		&& image->m_height >= kSlTexture_DetailMinSize;
}

#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlTextureLock.h"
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
    static void Create(SlRenderContext &, unsigned int, SlTextureCreationParams *, SlResPtr<SlTexture> *);
    IDirect3DSurface9 *GetSurfaceLevel(SlRenderContext &, unsigned int, unsigned int);
    void SetSurface(IDirect3DSurface9 *surface);  // 0x00444720 (this in ESI, the surface in EDI on the PC)
    void GetSize(int*, int*);  // 0x00444340
    void Create(SlRenderContext&, const SlTextureCreationParams*);  // 0x00444360
    // SetSurface(IDirect3DSurface9*);  // 0x00444720
    void Lock(SlRenderContext&, SlTextureLock*, unsigned int, unsigned int, unsigned int);  // 0x004447E0
    void Unlock(SlRenderContext&, SlTextureLock*, unsigned int, unsigned int);  // 0x00444A00
    // GetSurfaceLevel(SlRenderContext&, unsigned int, unsigned int);  // 0x00444A80
    // Create(SlRenderContext&, unsigned int, SlTextureCreationParams*, SlResPtr<SlTexture>*) static;  // 0x00444AF0
    void SaveToFile(SlRenderContext&, const char*);  // 0x00444C60

    SlTexture * m_pOwner; // +0x0
    union { IDirect3DBaseTexture9 * m_pTexture; IDirect3DTexture9 * m_p2D; IDirect3DVolumeTexture9 * m_pVolume; IDirect3DCubeTexture9 * m_pCube; }; // +0x4
    IDirect3DSurface9 * m_pSurface; // +0x8
    union { IDirect3DSurface9 * m_pSurfaceC; IDirect3DTexture9 * m_pLockCopy; }; // +0xC
    int m_pool; // +0x10
    unsigned int m_usage; // +0x14
    unsigned int m_imageSize; // +0x18
    const SlDdsFile * m_pImage; // +0x1C
};

void SlTexturePlatform_CreateDeviceTexture(SlTexture_Platform* platform, SlRenderContext* context);  // 0x004443D0
void SlTexture_AdoptDeviceTexture(SlTexture* texture, const SlTexture* previous);  // 0x004445A0
void SlRenderDevice_UnregisterResource(void* platform);                                // 0x00447770
void SlRenderDevice_RestoreResources(SlRenderContext* context);                      // 0x00448060
void SlRenderDevice_LoseResources(SlRenderContext* context);                         // 0x004480D0
void SlTexturePlatform_Construct(SlTexture_Platform* platform, SlTexture* owner);

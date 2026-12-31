// A texture's Direct3D part: the owning texture, the device texture, two more device objects, the pool
// (D3DPOOL_MANAGED unless the texture is made otherwise) and the file image it is made from (size, data, a DDS image:
// depth, mip count). A texture outside the managed pool keeps a device listener (SlTextureDeviceListener, pointing
// back at the part) in the render device's map so that it can be made again after a device reset.
#include "SlTexture_Platform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlTextureRegistration.h"
#include "SlRenderContext.h"
#include "SlRenderDevice.h"
#include "SlRender/Common/SlTexture.inl"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlRender/Common/SlResourceCounter.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlStringT.h"
#include "SlDdsTexture_Platform.h"
#include <map>
#include <stdio.h>

namespace
{
	typedef SlRenderDeviceListener DeviceListener;
	typedef SlRenderDeviceListenerMap DeviceListenerMap;

	const unsigned int kUsageRenderTarget = D3DUSAGE_RENDERTARGET;
	const unsigned int kUsageDepthStencil = D3DUSAGE_DEPTHSTENCIL;

	// The name and description of a texture creation's error (the original asked DxErr, which the Windows SDK
	// does not have: the errors a creation gives are listed, any other shown by its number).
	void GetCreateError(HRESULT result, const char*& error, const char*& description)
	{
		static __declspec(thread) char number[16];  // (textures load on several threads)
		switch (static_cast<unsigned int>(result))
		{
		case 0x8876017Cu: error = "D3DERR_OUTOFVIDEOMEMORY"; description = "Out of video memory"; return;
		case 0x8876086Cu: error = "D3DERR_INVALIDCALL"; description = "Invalid call"; return;
		case 0x8876086Au: error = "D3DERR_NOTAVAILABLE"; description = "This device does not support the queried technique"; return;
		case 0x88760868u: error = "D3DERR_DEVICELOST"; description = "The device has been lost but cannot be reset at this time"; return;
		case 0x88760B54u: error = "D3DXERR_INVALIDDATA"; description = "Invalid data"; return;
		case 0x8007000Eu: error = "E_OUTOFMEMORY"; description = "Ran out of memory"; return;
		case 0x80070057u: error = "E_INVALIDARG"; description = "An invalid parameter was passed to the returning function"; return;
		}
		sprintf_s(number, "0x%08X", static_cast<unsigned int>(result));
		error = number;
		description = "Unknown error";
	}

	// A creation's result checked, a failure logged: the texture's name is an argument, the error's
	// name read before its description.
	inline void CheckCreateResult(HRESULT result, const char* kind, const char* name)
	{
		if (FAILED(result))
		{
			const char* error;
			const char* description;
			GetCreateError(result, error, description);
			SlDebugPrintf(SlDebugLevel_Error, "DX Failed to create %s texture %s . Error: %s -> %s", kind, name, error, description);
		}
	}
}

unsigned int g_SlTexture_Platform_cubeMapsSaved;  // 0x00EEC474 numbers the files of each cube map saved
unsigned int g_SlTexture_Platform_skipMips = 0;

void SlTexture_AdoptDeviceTexture(SlTexture* texture, const SlTexture* previous)
{
	const SlTexture* const owner = texture->m_platform.m_pOwner;
	if (owner->m_depth == previous->m_depth && owner->m_width == previous->m_width && owner->m_height == previous->m_height && owner->m_format == previous->m_format)
	{
		IDirect3DBaseTexture9* const device = previous->m_platform.m_pTexture;
		texture->m_platform.m_pTexture = device;
		if (device != 0)
		{
			device->AddRef();
		}
	}
}

// The device texture made from the file image: a cube map for a cube texture, a volume for an image deeper than 1, a
// plain texture otherwise; a failure is reported with the Direct3D error. The original had D3DX make them
// (D3DXCreate*TextureFromFileInMemoryEx, no filtering); SlDdsTexture makes them the same way.
void __fastcall SlTexturePlatform_CreateFromFileInMemory(SlTexture_Platform* platform, SlRenderContext* context)
{
	if (platform->m_pTexture != 0)
	{
		return;
	}
	IDirect3DDevice9* const device = context->m_pDevice;
	const SlDdsFile* const image = platform->m_pImage;
	const unsigned int size = platform->m_imageSize;
	const D3DPOOL pool = static_cast<D3DPOOL>(platform->m_pool);
	unsigned int mips = image->m_mipMapCount;
	if (mips == 0)
	{
		mips = 1;
	}
	const char* const name = platform->m_pOwner->m_pName;
	HRESULT result;
	if (platform->m_pOwner->m_cubeMap == 0)
	{
		if (image->m_depth < 2)
		{
			// not in the original: <graphics><texturelevel> (g_SlTexture_Platform_skipMips); D3DX leaves out the file's
			// largest levels
			unsigned int skip = 0;
			if (SlTexture_IsDetailImage(image))
			{
				skip = g_SlTexture_Platform_skipMips < mips ? g_SlTexture_Platform_skipMips : mips - 1;
				const unsigned int shorter = image->m_width < image->m_height ? image->m_width : image->m_height;
				while (skip != 0 && (shorter >> skip) < kSlTexture_DetailMinSize)
				{
					--skip;
				}
			}
			result = SlDdsTexture_Create(device, image, size, mips - skip, skip, pool, name, &platform->m_p2D);
		}
		else
		{
			result = SlDdsTexture_CreateVolume(device, image, size, mips, pool, name, &platform->m_pVolume);
		}
		CheckCreateResult(result, "file", platform->m_pOwner->m_pName);
	}
	else
	{
		result = SlDdsTexture_CreateCube(device, image, size, mips, pool, name, &platform->m_pCube);
		CheckCreateResult(result, "cube map file", platform->m_pOwner->m_pName);
	}
}

// a texture's device side let go when its resource goes: counted down, its listener taken out
// (a texture outside the managed pool) and its device objects released
void SlTexture_Platform_UnRegister(SlTexture* texture)
{
	InterlockedDecrement(&g_SlTextureCounter.m_count);
	if (texture->m_platform.m_pool != D3DPOOL_MANAGED)
	{
		SlRenderDevice_UnregisterResource(&texture->m_platform);
	}
	if (texture->m_platform.m_pTexture != 0)
	{
		texture->m_platform.m_pTexture->Release();
	}
	texture->m_platform.m_pTexture = 0;
	if (texture->m_platform.m_pSurface != 0)
	{
		texture->m_platform.m_pSurface->Release();
	}
	texture->m_platform.m_pSurface = 0;
	if (texture->m_platform.m_pSurfaceC != 0)
	{
		texture->m_platform.m_pSurfaceC->Release();
	}
	texture->m_platform.m_pSurfaceC = 0;
}

// the platform part of a new texture, listening to the device from the start
void SlTexturePlatform_Construct(SlTexture_Platform* platform, SlTexture* owner)
{
	platform->m_pOwner = owner;
	platform->m_pTexture = 0;
	platform->m_pSurface = 0;
	platform->m_pSurfaceC = 0;
	platform->m_pool = D3DPOOL_MANAGED;
	platform->m_imageSize = 0;
	platform->m_pImage = 0;
	SlRenderDevice_AddListener<SlTextureDeviceListener>(platform, platform);
}

// a texture's device side made when its resource arrives (managed pool first; the create can
// move it to another pool, which then needs a listener)
void __stdcall SlTexture_Platform_Register(SlTexture* texture, SlRenderContext* context)
{
	InterlockedIncrement(&g_SlTextureCounter.m_count);
	SlTexture_Platform* const platform = &texture->m_platform;
	platform->m_pool = D3DPOOL_MANAGED;
	SlTexturePlatform_CreateFromFileInMemory(platform, context);
	if (platform->m_pool == D3DPOOL_MANAGED)
	{
		return;
	}
	SlRenderDevice_AddListener<SlTextureDeviceListener>(platform, platform);
}

// The texture resource's handlers (type hash "SlTexture"), as for the material resources: done at
// once on the render thread, queued as a render task otherwise.
void SlTextureRegistration::RegisterTexture(SlRenderContext& context, void* data)
{
	SlTexture_Platform_Register(static_cast<SlTexture*>(data), &context);
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4);
}

unsigned int SlTextureRegistration::RegisterTexture(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		SlTextureRegistration::RegisterTexture(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlTextureRegistration::RegisterTexture, data, 0);
	}
	return 1;
}

void SlTextureRegistration::UnRegisterTexture(SlRenderContext&, void* data)
{
	SlTexture_Platform_UnRegister(static_cast<SlTexture*>(data));
}

unsigned int SlTextureRegistration::UnRegisterTexture(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		SlTexture_Platform_UnRegister(static_cast<SlTexture*>(data));
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlTextureRegistration::UnRegisterTexture, data, 0);
	}
	return 1;
}

// The render device's listeners: a resource outside the managed pool is told when the device is lost and when it has
// been reset, with the render context. A listener taken out is destroyed (not freeing) and freed.
void SlRenderDevice_UnregisterResource(void* platform)
{
	const DeviceListenerMap::iterator it = g_SlRenderDevice->m_listeners.find(reinterpret_cast<size_t>(platform));
	if (it == g_SlRenderDevice->m_listeners.end())
	{
		return;
	}
	DeviceListener* const listener = it->second;
	if (listener != 0)
	{
		listener->~DeviceListener();
		g_SlRenderAllocator.Free(listener);
	}
	g_SlRenderDevice->m_listeners.erase(it);
}

void SlRenderDevice_RestoreResources(SlRenderContext* context)
{
	for (DeviceListenerMap::iterator it = g_SlRenderDevice->m_listeners.begin(); it != g_SlRenderDevice->m_listeners.end(); ++it)
	{
		it->second->OnDeviceReset(*context);
	}
}

void SlRenderDevice_LoseResources(SlRenderContext* context)
{
	for (DeviceListenerMap::iterator it = g_SlRenderDevice->m_listeners.begin(); it != g_SlRenderDevice->m_listeners.end(); ++it)
	{
		it->second->OnDeviceLost(*context);
	}
}

// After a device reset: a texture outside the managed pool is made again, from its file image when
// it has one, from its description otherwise
void SlTextureDeviceListener::OnDeviceReset(SlRenderContext& context)
{
	SlTexture_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pool != D3DPOOL_MANAGED)
	{
		if (platform->m_pImage != 0)
		{
			SlTexturePlatform_CreateFromFileInMemory(platform, &context);
			return;
		}
		SlTexturePlatform_CreateDeviceTexture(platform, &context);
	}
}

// When the device is lost: a texture outside the managed pool lets its device objects go
void SlTextureDeviceListener::OnDeviceLost(SlRenderContext&)
{
	SlTexture_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pool != D3DPOOL_MANAGED)
	{
		if (platform->m_pTexture != 0)
		{
			platform->m_pTexture->Release();
		}
		platform->m_pTexture = 0;
		if (platform->m_pSurface != 0)
		{
			platform->m_pSurface->Release();
		}
		platform->m_pSurface = 0;
		if (platform->m_pSurfaceC != 0)
		{
			platform->m_pSurfaceC->Release();
		}
		platform->m_pSurfaceC = 0;
	}
}

// the Direct3D format of each of the engine's texture formats, and its bits per pixel
struct SlTextureFormatDesc
{
	D3DFORMAT m_format; // +0x00
	unsigned int m_bitsPerPixel; // +0x04
};

const SlTextureFormatDesc g_SlTextureFormats[22] =
{
	{ D3DFMT_UNKNOWN, 0 },
	{ D3DFMT_A8R8G8B8, 32 },
	{ D3DFMT_L8, 8 },
	{ D3DFMT_G16R16, 32 },
	{ D3DFMT_DXT1, 4 },
	{ D3DFMT_DXT3, 8 },
	{ D3DFMT_DXT5, 8 },
	{ D3DFMT_D16, 16 },
	{ D3DFMT_D24S8, 32 },
	{ D3DFMT_D32, 32 },
	{ static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z')), 32 },
	{ D3DFMT_R16F, 16 },
	{ D3DFMT_G16R16F, 32 },
	{ D3DFMT_A16B16G16R16F, 64 },
	{ D3DFMT_A16B16G16R16F, 64 },
	{ D3DFMT_R32F, 32 },
	{ D3DFMT_G32R32F, 64 },
	{ D3DFMT_A32B32G32R32F, 128 },
};  // 0x00A621D8

// the texture becomes the given surface (a device back buffer): what it held is released, and its
// size, pool and format are read from the surface
void SlTexture_Platform::SetSurface(IDirect3DSurface9* surface)
{
	if (m_pSurface != 0)
	{
		m_pSurface->Release();
		m_pSurface = 0;
	}
	if (m_pTexture != 0)
	{
		m_pTexture->Release();
		m_pTexture = 0;
	}
	if (m_pSurfaceC != 0)
	{
		m_pSurfaceC->Release();
		m_pSurfaceC = 0;
	}
	if (surface != 0)
	{
		D3DSURFACE_DESC description;
		surface->GetDesc(&description);
		m_pool = description.Pool;
		m_pOwner->m_width = description.Width;
		m_pOwner->m_height = description.Height;
		m_pOwner->m_format = 0;
		m_pOwner->m_arraySize = 1;
		for (unsigned int format = 0; format < 22; ++format)
		{
			if (g_SlTextureFormats[format].m_format == description.Format)
			{
				m_pOwner->m_format = format;
				break;
			}
		}
		surface->AddRef();
	}
	m_pSurface = surface;
}

// the lock's copy, when it went through one, is finished with; otherwise the texture's own level
void SlTexture_Platform::Unlock(SlRenderContext&, SlTextureLock* lock, unsigned int level, unsigned int face)
{
	if (lock->m_pBits != 0)
	{
		if (m_pLockCopy != 0)
		{
			m_pLockCopy->UnlockRect(0);
			m_pLockCopy->Release();
			m_pLockCopy = 0;
		}
		else if (m_pOwner->m_cubeMap != 0)
		{
			m_pCube->UnlockRect(static_cast<D3DCUBEMAP_FACES>(face), level);
		}
		else if (m_pOwner->m_depth > 1)
		{
			m_pVolume->UnlockBox(level);
		}
		else
		{
			m_p2D->UnlockRect(level);
		}
	}
}

// the surface of a level and face with a reference added: the surface the texture holds, a cube's
// face or a plain texture's level (a texture of one level at most; otherwise nothing)
IDirect3DSurface9* SlTexture_Platform::GetSurfaceLevel(SlRenderContext&, unsigned int level, unsigned int face)
{
	IDirect3DSurface9* surface = 0;
	if (m_pSurface != 0)
	{
		surface = m_pSurface;
		surface->AddRef();
		return surface;
	}
	if (m_pOwner->m_cubeMap != 0)
	{
		if (m_pCube != 0)  // (not in the original: none while the device is lost)
		{
			m_pCube->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(face), level, &surface);
		}
		return surface;
	}
	if (m_pOwner->m_depth <= 1 && m_p2D != 0)
	{
		m_p2D->GetSurfaceLevel(level, &surface);
	}
	return surface;
}

// The device texture made from the owner's description; whatever the part held before is released.
// A depth format is one level of depth stencil in the default pool.
void SlTexturePlatform_CreateDeviceTexture(SlTexture_Platform* platform, SlRenderContext* context)
{
	SlTexture* owner = platform->m_pOwner;
	if (owner->m_width < 2)
	{
		owner->m_width = 1;
	}
	owner = platform->m_pOwner;
	if (owner->m_height < 2)
	{
		owner->m_height = 1;
	}
	if (platform->m_pTexture != 0)
	{
		platform->m_pTexture->Release();
		platform->m_pTexture = 0;
	}
	if (platform->m_pSurface != 0)
	{
		platform->m_pSurface->Release();
		platform->m_pSurface = 0;
	}
	if (platform->m_pSurfaceC != 0)
	{
		platform->m_pSurfaceC->Release();
		platform->m_pSurfaceC = 0;
	}

	IDirect3DDevice9* const device = context->m_pDevice;
	owner = platform->m_pOwner;
	const D3DPOOL pool = static_cast<D3DPOOL>(platform->m_pool);
	const D3DFORMAT format = g_SlTextureFormats[owner->m_format].m_format;
	if (pool == D3DPOOL_DEFAULT && SlDisplay_Platform_SimulatedLoss() != 0)
	{
		return;  // as on a lost device; the listener makes it after the reset
	}
	if (platform->m_usage == kUsageDepthStencil)
	{
		const HRESULT result = device->CreateTexture(owner->m_width, owner->m_height, 1, kUsageDepthStencil, format, pool, &platform->m_p2D, 0);
		CheckCreateResult(result, "depth stencil", platform->m_pOwner->m_pName);
		return;
	}

	const unsigned int usage = platform->m_usage;
	const unsigned int levels = owner->m_arraySize;
	if (owner->m_cubeMap != 0)
	{
		const HRESULT result = device->CreateCubeTexture(owner->m_width, levels, usage, format, pool, &platform->m_pCube, 0);
		CheckCreateResult(result, "cube map", platform->m_pOwner->m_pName);
	}
	else if (owner->m_depth > 1)
	{
		const HRESULT result = device->CreateVolumeTexture(owner->m_width, owner->m_height, owner->m_depth, levels, usage, format, pool, &platform->m_pVolume, 0);
		CheckCreateResult(result, "volume", platform->m_pOwner->m_pName);
	}
	else
	{
		const HRESULT result = device->CreateTexture(owner->m_width, owner->m_height, levels, usage, format, pool, &platform->m_p2D, 0);
		CheckCreateResult(result, "", platform->m_pOwner->m_pName);
	}
	if (platform->m_pTexture != 0)
	{
		platform->m_pOwner->m_arraySize = platform->m_pTexture->GetLevelCount();
	}
}

// The part's usage and pool from the creation parameters: depth formats and render targets stay in
// the default pool, and a render target with a luminance format becomes a colour one.
void SlTexture_Platform::Create(SlRenderContext& context, const SlTextureCreationParams* params)
{
	const unsigned int format = m_pOwner->m_format;
	if (format == 8 || format == 9 || format == 10)
	{
		m_pool = D3DPOOL_DEFAULT;
		m_usage = kUsageDepthStencil;
	}
	else
	{
		m_pool = params->m_pool;
		m_usage = params->m_usage;
		if (params->m_renderTarget != 0)
		{
			m_usage |= kUsageRenderTarget;
			m_pool = D3DPOOL_DEFAULT;
			if (m_pOwner->m_format == 2)
			{
				m_pOwner->m_format = 1;
			}
		}
	}
	SlTexturePlatform_CreateDeviceTexture(this, &context);
}

// A number of textures, one for each set of creation parameters.
void SlTexture_Platform::Create(SlRenderContext& context, unsigned int count, SlTextureCreationParams* params, SlResPtr<SlTexture>* textures)
{
	for (; count != 0; --count, ++params, ++textures)
	{
		*textures = SlTexture_Create();
		(*textures)->Create(context, *params);
	}
}

// A texture in the default pool can't be locked: the level is read back into a system-memory copy (kept for Unlock)
// and that is locked. Everything else locks its own level, cube face or volume slice. The last argument is not read.
void SlTexture_Platform::Lock(SlRenderContext& context, SlTextureLock* lock, unsigned int level, unsigned int face, unsigned int)
{
	lock->m_pitch = 0;
	lock->m_pBits = 0;
	// (the original gave nothing while the device is lost; Direct3D's locks work then too, and what a managed-pool
	// texture is given stays. A default pool texture may be missing until the reset: nothing is given then)
	if (m_pool == D3DPOOL_DEFAULT)
	{
		IDirect3DDevice9* const device = context.m_pDevice;
		IDirect3DSurface9* const surface = GetSurfaceLevel(context, level, face);
		if (surface == 0)
		{
			return;
		}
		D3DSURFACE_DESC desc;
		surface->GetDesc(&desc);
		device->CreateTexture(desc.Width, desc.Height, 1, D3DUSAGE_DYNAMIC, desc.Format, D3DPOOL_SYSTEMMEM, &m_pLockCopy, 0);
		IDirect3DSurface9* copy;
		m_pLockCopy->GetSurfaceLevel(0, &copy);
		device->GetRenderTargetData(surface, copy);
		surface->Release();
		copy->Release();
		D3DLOCKED_RECT locked;
		m_pLockCopy->LockRect(0, &locked, 0, 0);
		lock->m_pitch = locked.Pitch;
		lock->m_pBits = static_cast<char*>(locked.pBits);
		return;
	}
	if (m_pTexture == 0)
	{
		return;
	}
	if (m_pOwner->m_cubeMap != 0)
	{
		D3DLOCKED_RECT locked = { 0, 0 };
		m_pCube->LockRect(static_cast<D3DCUBEMAP_FACES>(face), level, &locked, 0, 0);
		lock->m_pitch = locked.Pitch;
		lock->m_pBits = static_cast<char*>(locked.pBits);
	}
	else if (m_pOwner->m_depth > 1)
	{
		D3DBOX box;
		box.Left = 0;
		box.Top = 0;
		box.Right = m_pOwner->m_width;
		box.Bottom = m_pOwner->m_height;
		box.Front = face;
		box.Back = face + 1;
		D3DLOCKED_BOX locked = { 0, 0, 0 };
		m_pVolume->LockBox(level, &locked, &box, 0);
		lock->m_pitch = locked.RowPitch;
		lock->m_pBits = static_cast<char*>(locked.pBits);
	}
	else
	{
		D3DLOCKED_RECT locked = { 0, 0 };
		m_p2D->LockRect(level, &locked, 0, 0);
		lock->m_pitch = locked.Pitch;
		lock->m_pBits = static_cast<char*>(locked.pBits);
	}
}

// Writes the texture out under a lower case name. A format 1 texture goes to a .bmp, others to a .dds; a cube map
// writes each face to a file of its own, numbered by how many cube maps were saved, then the whole map. (The original
// had D3DX write them; SlDdsTexture does.)
int SlTexture_Platform::SaveToFile(SlRenderContext& context, const char* name)
{
	if (m_pOwner->m_cubeMap == 0)
	{
		SlStringT<char> path(name);
		path.SetToLower();
		SlTextureLock lock;
		m_pOwner->m_platform.Lock(context, &lock, 0, 0, 1);
		HRESULT result;
		// (a volume texture's surfaces are not a 2D texture's: it goes to a .dds)
		if (m_pOwner->m_format == 1 && m_pOwner->m_depth < 2)
		{
			path += ".bmp";
			IDirect3DSurface9* surface = 0;
			result = m_p2D->GetSurfaceLevel(0, &surface);
			if (SUCCEEDED(result))
			{
				result = SlDdsTexture_SaveSurface(context.m_pDevice, surface, path.AsChar(), kSlImageFile_Bmp);
				surface->Release();
			}
		}
		else
		{
			path += ".dds";
			result = SlDdsTexture_Save(context.m_pDevice, m_pTexture, path.AsChar());
		}
		m_pOwner->m_platform.Unlock(context, &lock, 0, 0);
		return SUCCEEDED(result);
	}
	else
	{
		SlStringT<char> path(name);
		path.SetToLower();
		HRESULT result = S_OK;
		const char* const faces[6] = { "_0_px", "_1_nx", "_2_py", "_3_ny", "_4_pz", "_5_nz" };
		for (unsigned int i = 0; i < 6; ++i)
		{
			SlTextureLock lock;
			m_pOwner->m_platform.Lock(context, &lock, 0, i, 1);
			SlStringT<char> file("");
			file.Sprintf("%s_%d_%s", path.AsChar(), g_SlTexture_Platform_cubeMapsSaved, faces[i]);
			IDirect3DSurface9* surface = 0;
			m_pCube->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(i), 0, &surface);
			SlImageFileType type;
			if (m_pOwner->m_format == 1)
			{
				file += ".bmp";
				type = kSlImageFile_Bmp;
			}
			else
			{
				file += ".dds";
				type = kSlImageFile_Dds;
			}
			result |= SlDdsTexture_SaveSurface(context.m_pDevice, surface, file.AsChar(), type);
			surface->Release();
			m_pOwner->m_platform.Unlock(context, &lock, 0, i);
		}
		++g_SlTexture_Platform_cubeMapsSaved;
		path += ".dds";
		result |= SlDdsTexture_Save(context.m_pDevice, m_pTexture, path.AsChar());
		return result == S_OK;
	}
}

// the size of the texture this platform part belongs to
void SlTexture_Platform::GetRenderSize(int* width, int* height)
{
	*width = m_pOwner->m_width;
	*height = m_pOwner->m_height;
}

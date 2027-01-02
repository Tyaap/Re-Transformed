// The Direct3D 9 side of the display: an event query (created when the device
// supports it) is issued at the end of a frame's commands (the flag remembers that
// one is pending); a lost device that can be reset again (D3DERR_DEVICENOTRESET) is reset, and the
// render context remembers whether the device is still not usable. A resize of the window
// leaves the new back buffer size for the next present, which resets the device.
#include "SlDisplay_Platform.h"
#include "SlHdr.h"
#include "SlDisplayCapture.h"
#include "SlDisplayWatch.h"
#include "SlFrameLatency.h"
#include "SlFrameProfile.h"
#include "SlRenderProbe.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SlParticle/Common/SlSemaphore.h"
#include "ExternalLibraries/dxvk/SlDxvk.h"
#include "SlRender/Common/SlRenderBufferChainBase.h"
#include "SlRender/Common/SlRenderBuffer.h"
#include "SlDeviceResourceCache.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/Common/SlRendererStatics.h"
#include "SlRender/Common/SlRendererInitCommand.h"
#include "SlTexture_Platform.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaterialRegistration_Platform.h"
#include <malloc.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
	// Guessed: the names.
	enum
	{
		kFormat_Depth8 = 8,
		kFormat_Depth9 = 9,
		kFormat_Depth10 = 10
	};
}

// Not from the original game: the frame cap's period, in seconds (the original's present limiter waited 1/60; 0: no
// cap). The main thread builds frames no faster (SeApp's tick loop), so the present does not wait. Settings
// set it.
double g_SlDisplay_MinPresentTime = 0.0;
// Not from the original game: the full screen refresh rate asked for (the original's 60), taken when the adapter
// offers it, else the adapter's desktop rate (0 asks for that: SlDisplay_Platform_FullScreenRefresh). Settings set it
// (0 by default).
unsigned int g_SlDisplay_FullScreenRefresh = 0;
// Not from the original game: Direct3D 9 on Vulkan through DXVK when nonzero (the <vulkan> setting, 1 by default);
// whether the device was made that way
unsigned int g_SlDisplay_Vulkan = 0;
unsigned int g_SlDisplay_VulkanUsed = 0;
// the <resizablebar> setting (1 by default)
unsigned int g_SlDisplay_VulkanResizableBar = 1;
// the <lowlatency> setting (2 by default)
unsigned int g_SlDisplay_LowLatency = 0;

IDirect3DDevice9* g_SlDisplay_D3DDevice;  // 0x00E99054
SlResPtr<SlTexture> g_SlDefaultColourTarget;  // 0x00EBFF88
IDirect3DQuery9* g_SlDisplay_EventQuery;  // 0x00E9A8F0
int g_SlDisplay_EventQueryIssued;  // 0x00E9A8F4
int g_SlDisplay_EventQuerySupported;  // 0x00E9A8F8
unsigned int g_SlDisplay_PendingWidth;  // 0x00E99014 (the back buffer size a resize asked for)
unsigned int g_SlDisplay_PendingHeight;  // 0x00E99018
int g_SlDisplay_ResizePending;  // 0x00E9A8FC
int g_SlDisplay_Platform_WindowClosed;  // 0x00E9A900 (SlDisplay_Platform_Present stops presenting)
SlResPtr<SlTexture> g_SlDefaultDepthTarget;  // 0x00EBFF8C
SlInterlockedS32 g_SlRenderer_LockCount;  // 0x00EBFF90
IDirect3D9* g_SlDisplay_D3D;  // 0x00E99058
namespace
{
	unsigned int SlDisplay_Platform_FullScreenRefresh(unsigned int adapter, unsigned int width, unsigned int height);  // below CreateDevice
	unsigned int g_SlDisplay_Platform_adapter = 0;  // not in the original: the device's adapter (CreateDevice)
}
SlSemaphore g_SlRenderer_DeviceSemaphore;  // 0x00BC1B7C held while the device is used
IUnknown* g_SlDisplay_DeviceObject;  // 0x00E9A914
SlDeviceResourceCache* g_SlDisplay_DeviceResources;  // 0x00E99084
D3DPRESENT_PARAMETERS g_SlDisplay_Platform_presentParams;  // 0x00E9901C what the device was made and is reset with
int g_SlDisplay_isWidescreen = 1;  // 0x00BC1334 the display is 16:9
int g_SlRenderer_deferredShading = 1;  // 0x00BC1340 deferred shading: the depth target's format is 10 rather than 8
unsigned int g_SlDisplay_Platform_resetting;  // 0x00E9A904 the device could not be reset this time
LARGE_INTEGER g_SlDisplay_Platform_counterNow;  // 0x00E9A8E8 the counter now

// the GPU has caught up with the query IssueEventQuery put in the command stream
void SlDisplay_Platform::WaitForEventQuery()
{
	if (g_SlDisplay_EventQuery != 0 && g_SlDisplay_EventQueryIssued == 1)
	{
		BOOL finished = FALSE;
		while (g_SlDisplay_EventQuery->GetData(&finished, sizeof(finished), D3DGETDATA_FLUSH) == S_FALSE)
		{
			SwitchToThread();
		}
		g_SlDisplay_EventQueryIssued = 0;
	}
}

void SlDisplay_Platform::IssueEventQuery()
{
	if (g_SlDisplay_EventQuery != 0 && g_SlDisplay_EventQuerySupported == 1)
	{
		g_SlDisplay_EventQueryIssued = 1;
		g_SlDisplay_EventQuery->Issue(D3DISSUE_END);
	}
}

// Not in the original (SlRenderDevice.h). The smaller blocks are kept: a lock may still be writing to one.
void* SlRenderDevice_GetLostMemory(unsigned int size)
{
	static void* block = 0;
	static unsigned int blockSize = 0;
	if (size > blockSize)
	{
		blockSize = size > blockSize * 2 ? size : blockSize * 2;
		block = _aligned_malloc(blockSize, 16);
	}
	return block;
}

// Not in the original: SART_DEVICELOST="from,to,from,to,..." (seconds from the first call) makes the device count as
// lost from each first time to the second; it is then reset, as a lost one is. Nonzero while it counts as lost.
unsigned int SlDisplay_Platform_SimulatedLoss()
{
	static const char* const times = getenv("SART_DEVICELOST");
	if (times == 0)
	{
		return 0;
	}
	static const ULONGLONG start = GetTickCount64();
	const double now = static_cast<double>(GetTickCount64() - start) / 1000.0;
	const char* at = times;
	double from;
	double to;
	int used = 0;
	while (sscanf_s(at, "%lf,%lf%n", &from, &to, &used) == 2)
	{
		if (now >= from && now < to)
		{
			return 1;
		}
		at += used;
		if (*at == ',')
		{
			++at;
		}
	}
	return 0;
}

namespace
{
	unsigned int g_SlDisplay_Platform_simulatedLoss = 0;
}

void SlDisplay_Platform::ResetLostDevice(SlRenderContext& context)
{
	if (SlDisplay_Platform_SimulatedLoss() != 0)
	{
		if (g_SlDisplay_Platform_simulatedLoss == 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "SART_DEVICELOST: device lost");
		}
		g_SlDisplay_Platform_simulatedLoss = 1;
		context.m_deviceLost = 1;
		return;
	}
	HRESULT result = g_SlDisplay_D3DDevice->TestCooperativeLevel();
	if (g_SlDisplay_Platform_simulatedLoss != 0 && result == D3D_OK)
	{
		g_SlDisplay_Platform_simulatedLoss = 0;
		result = D3DERR_DEVICENOTRESET;
		SlDebugPrintf(SlDebugLevel_Info, "SART_DEVICELOST: device reset");
	}
	if (result == D3DERR_DEVICENOTRESET)
	{
		ResetDevice(context);
		result = g_SlDisplay_D3DDevice->TestCooperativeLevel();
	}
	context.m_deviceLost = result != D3D_OK;
}

// the window was resized (SeApp_Platform_WindowProc queues this on the render thread with the
// client width and height): the next present resets the device to that size
void SlDisplay_Platform::ResizeTask(SlRenderContext&, void* data)
{
	const unsigned int* const size = static_cast<const unsigned int*>(data);
	g_SlDisplay_PendingWidth = size[0];
	g_SlDisplay_PendingHeight = size[1];
	g_SlDisplay_ResizePending = 1;
}

// Everything of the display goes when the renderer shuts down (a task of the render thread).
void SlDisplay_Platform::ShutdownTask(SlRenderContext&, void*)
{
	if (g_SlDisplay_EventQuery != 0)
	{
		g_SlDisplay_EventQuery->Release();
		g_SlDisplay_EventQuery = 0;
	}
	g_SlDefaultColourTarget = SlResPtr<SlTexture>();
	g_SlDefaultDepthTarget = SlResPtr<SlTexture>();
	if (g_SlDisplay_D3DDevice != 0)
	{
		g_SlDisplay_D3DDevice->Release();
		g_SlDisplay_D3DDevice = 0;
	}
	if (g_SlDisplay_D3D != 0)
	{
		g_SlDisplay_D3D->Release();
		g_SlDisplay_D3D = 0;
	}
	g_SlRenderer_DeviceSemaphore.Destroy();
}

// The buffers read in a frame: each goes on one of the context's two lists when it is read, and when
// the list comes round its callbacks are told the read is complete, it gets locked again for the
// render thread and is handed back to its chain.
void SlRenderList_Append(SlRenderContext& context, ISlRenderBufferCB* buffer)
{
	const unsigned int frame = context.m_frame;
	buffer->m_queuedFrame = frame | 0x80000000;
	const unsigned int bank = frame & 1;
	ISlRenderBufferCB* const last = context.m_pQueuedLast[bank];
	context.m_pQueuedLast[bank] = buffer;
	if (last != 0)
	{
		last->m_pNextQueued = buffer;
		buffer->m_pNextQueued = 0;
		return;
	}
	context.m_pQueuedFirst[bank] = buffer;
	buffer->m_pNextQueued = 0;
}

void SlRenderList_Complete(SlRenderContext& context, unsigned int bank)
{
	ISlRenderBufferCB* buffer = context.m_pQueuedFirst[bank];
	context.m_pQueuedFirst[bank] = 0;
	context.m_pQueuedLast[bank] = 0;
	for (; buffer != 0; buffer = buffer->m_pNextQueued)
	{
		buffer->m_queuedFrame = 0;
		if (buffer->m_readPending != 0)
		{
			ISlRenderBufferCB* callback = buffer->m_pNext;
			buffer->m_readPending = 0;
			buffer->m_writing = 0;
			for (; callback != 0; callback = callback->m_pNext)
			{
				callback->cb_ReadComplete(context);
			}
			buffer->cb_ReadComplete(context);
			if (buffer->m_locked == 0)
			{
				buffer->m_locked = 1;
				buffer->cb_RT_Lock(context);
				for (callback = buffer->m_pNext; callback != 0; callback = callback->m_pNext)
				{
					callback->cb_RT_Lock(context);
				}
			}
			buffer->m_pChain->m_doler.ReleaseBit(buffer->m_index);
		}
	}
}

void SlScene_FlushPrims(SlRenderContext& context, void*)
{
	const unsigned int bank = context.m_frame & 1;
	SlRenderList_Complete(context, bank ^ 1);
	SlRenderList_Complete(context, bank);
}

SlDeviceResource::~SlDeviceResource()
{
	if (m_pFirst != 0)
	{
		m_pFirst->Release();
		m_pFirst = 0;
	}
	if (m_pSecond != 0)
	{
		m_pSecond->Release();
		m_pSecond = 0;
	}
}

SlDeviceResourceGroup::~SlDeviceResourceGroup()
{
	for (std::vector<SlDeviceResource*>::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
	{
		delete *it;
	}
	m_resources.clear();
}

// What a reset of the device lets go: a device object and the table of device resources.
void SlDisplay_ReleaseDeviceResources()
{
	if (g_SlDisplay_DeviceObject != 0)
	{
		g_SlDisplay_DeviceObject->Release();
		g_SlDisplay_DeviceObject = 0;
	}
	if (g_SlDisplay_DeviceResources != 0)
	{
		g_SlDisplay_DeviceResources->m_groups.clear();
	}
}

// A device that was reset has Direct3D's defaults again, and the cache says so.
void SlRenderContext::ResetStateCache()
{
	m_renderStates[D3DRS_FILLMODE] = D3DFILL_SOLID;
	m_renderStates[D3DRS_CULLMODE] = D3DCULL_CCW;
	m_renderStates[D3DRS_ALPHAFUNC] = D3DCMP_ALWAYS;
	m_renderStates[D3DRS_STENCILFUNC] = D3DCMP_ALWAYS;
	m_renderStates[D3DRS_ZENABLE] = D3DZB_TRUE;
	m_renderStates[D3DRS_SHADEMODE] = D3DSHADE_GOURAUD;
	m_renderStates[D3DRS_ZWRITEENABLE] = 1;
	m_renderStates[D3DRS_ALPHATESTENABLE] = 0;
	m_renderStates[D3DRS_LASTPIXEL] = 1;
	m_renderStates[D3DRS_SRCBLEND] = D3DBLEND_ONE;
	m_renderStates[D3DRS_DESTBLEND] = D3DBLEND_ZERO;
	m_renderStates[D3DRS_ZFUNC] = D3DCMP_LESSEQUAL;
	m_renderStates[D3DRS_ALPHAREF] = 0;
	m_renderStates[D3DRS_DITHERENABLE] = 0;
	m_renderStates[D3DRS_ALPHABLENDENABLE] = 0;
	m_renderStates[D3DRS_FOGENABLE] = 0;
	m_renderStates[D3DRS_SPECULARENABLE] = 0;
	m_renderStates[D3DRS_FOGCOLOR] = 0;
	m_renderStates[D3DRS_FOGTABLEMODE] = D3DFOG_NONE;
	m_renderStates[D3DRS_FOGSTART] = 0;
	m_renderStates[D3DRS_FOGEND] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_FOGDENSITY] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_RANGEFOGENABLE] = 0;
	m_renderStates[D3DRS_STENCILENABLE] = 0;
	m_renderStates[D3DRS_STENCILFAIL] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_STENCILZFAIL] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_STENCILPASS] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_STENCILREF] = 0;
	m_renderStates[D3DRS_STENCILMASK] = 0xFFFFFFFF;
	m_renderStates[D3DRS_STENCILWRITEMASK] = 0xFFFFFFFF;
	m_renderStates[D3DRS_TEXTUREFACTOR] = 0xFFFFFFFF;
	m_renderStates[D3DRS_WRAP0] = 0;
	m_renderStates[D3DRS_WRAP1] = 0;
	m_renderStates[D3DRS_WRAP2] = 0;
	m_renderStates[D3DRS_WRAP3] = 0;
	m_renderStates[D3DRS_WRAP4] = 0;
	m_renderStates[D3DRS_WRAP5] = 0;
	m_renderStates[D3DRS_WRAP6] = 0;
	m_renderStates[D3DRS_WRAP7] = 0;
	m_renderStates[D3DRS_CLIPPING] = 1;
	m_renderStates[D3DRS_LIGHTING] = 1;
	m_renderStates[D3DRS_AMBIENT] = 0;
	m_renderStates[D3DRS_FOGVERTEXMODE] = D3DFOG_NONE;
	m_renderStates[D3DRS_COLORVERTEX] = 1;
	m_renderStates[D3DRS_LOCALVIEWER] = 1;
	m_renderStates[D3DRS_NORMALIZENORMALS] = 0;
	m_renderStates[D3DRS_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1;
	m_renderStates[D3DRS_SPECULARMATERIALSOURCE] = D3DMCS_COLOR2;
	m_renderStates[D3DRS_AMBIENTMATERIALSOURCE] = D3DMCS_MATERIAL;
	m_renderStates[D3DRS_EMISSIVEMATERIALSOURCE] = D3DMCS_MATERIAL;
	m_renderStates[D3DRS_VERTEXBLEND] = D3DVBF_DISABLE;
	m_renderStates[D3DRS_CLIPPLANEENABLE] = 0;
	m_renderStates[D3DRS_POINTSIZE] = 0;
	m_renderStates[D3DRS_POINTSIZE_MIN] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_POINTSPRITEENABLE] = 0;
	m_renderStates[D3DRS_POINTSCALEENABLE] = 0;
	m_renderStates[D3DRS_POINTSCALE_A] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_POINTSCALE_B] = 0;
	m_renderStates[D3DRS_POINTSCALE_C] = 0;
	m_renderStates[D3DRS_MULTISAMPLEANTIALIAS] = 1;
	m_renderStates[D3DRS_MULTISAMPLEMASK] = 0xFFFFFFFF;
	m_renderStates[D3DRS_PATCHEDGESTYLE] = D3DPATCHEDGE_DISCRETE;
	m_renderStates[D3DRS_DEBUGMONITORTOKEN] = D3DDMT_ENABLE;
	m_renderStates[D3DRS_POINTSIZE_MAX] = 0x42800000;  // 64.0f
	m_renderStates[D3DRS_INDEXEDVERTEXBLENDENABLE] = 0;
	m_renderStates[D3DRS_COLORWRITEENABLE] = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA;
	m_renderStates[D3DRS_TWEENFACTOR] = 0;
	m_renderStates[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
	m_renderStates[D3DRS_POSITIONDEGREE] = D3DDEGREE_CUBIC;
	m_renderStates[D3DRS_MINTESSELLATIONLEVEL] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_MAXTESSELLATIONLEVEL] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_ADAPTIVETESS_Z] = 0x3F800000;  // 1.0f
	m_renderStates[D3DRS_BLENDFACTOR] = 0xFFFFFFFF;
	m_renderStates[D3DRS_NORMALDEGREE] = D3DDEGREE_LINEAR;
	m_renderStates[D3DRS_SCISSORTESTENABLE] = 0;
	m_renderStates[D3DRS_SLOPESCALEDEPTHBIAS] = 0;
	m_renderStates[D3DRS_ANTIALIASEDLINEENABLE] = 0;
	m_renderStates[D3DRS_ADAPTIVETESS_X] = 0;
	m_renderStates[D3DRS_ADAPTIVETESS_Y] = 0;
	m_renderStates[D3DRS_ADAPTIVETESS_W] = 0;
	m_renderStates[D3DRS_ENABLEADAPTIVETESSELLATION] = 0;
	m_renderStates[D3DRS_TWOSIDEDSTENCILMODE] = 0;
	m_renderStates[D3DRS_CCW_STENCILFAIL] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_CCW_STENCILZFAIL] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_CCW_STENCILPASS] = D3DSTENCILOP_KEEP;
	m_renderStates[D3DRS_CCW_STENCILFUNC] = D3DCMP_ALWAYS;
	m_renderStates[D3DRS_COLORWRITEENABLE1] = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA;
	m_renderStates[D3DRS_COLORWRITEENABLE2] = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA;
	m_renderStates[D3DRS_COLORWRITEENABLE3] = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA;
	m_renderStates[D3DRS_SRGBWRITEENABLE] = 0;
	m_renderStates[D3DRS_DEPTHBIAS] = 0;
	m_renderStates[D3DRS_WRAP8] = 0;
	m_renderStates[D3DRS_WRAP9] = 0;
	m_renderStates[D3DRS_WRAP10] = 0;
	m_renderStates[D3DRS_WRAP11] = 0;
	m_renderStates[D3DRS_WRAP12] = 0;
	m_renderStates[D3DRS_WRAP13] = 0;
	m_renderStates[D3DRS_WRAP14] = 0;
	m_renderStates[D3DRS_WRAP15] = 0;
	m_renderStates[D3DRS_SEPARATEALPHABLENDENABLE] = 0;
	m_renderStates[D3DRS_SRCBLENDALPHA] = D3DBLEND_ONE;
	m_renderStates[D3DRS_DESTBLENDALPHA] = D3DBLEND_ZERO;
	m_renderStates[D3DRS_BLENDOPALPHA] = D3DBLENDOP_ADD;
	for (unsigned int* sampler = m_samplerStates[0]; sampler != m_samplerStates[8]; sampler += 14)
	{
		sampler[D3DSAMP_ADDRESSU] = D3DTADDRESS_WRAP;
		sampler[D3DSAMP_ADDRESSV] = D3DTADDRESS_WRAP;
		sampler[D3DSAMP_ADDRESSW] = D3DTADDRESS_WRAP;
		sampler[D3DSAMP_BORDERCOLOR] = 0;
		sampler[D3DSAMP_MAGFILTER] = D3DTEXF_POINT;
		sampler[D3DSAMP_MINFILTER] = D3DTEXF_POINT;
		sampler[D3DSAMP_MIPFILTER] = D3DTEXF_NONE;
		sampler[D3DSAMP_MIPMAPLODBIAS] = 0;
		sampler[D3DSAMP_MAXMIPLEVEL] = 0;
		sampler[D3DSAMP_MAXANISOTROPY] = 1;
		sampler[D3DSAMP_SRGBTEXTURE] = 0;
		sampler[D3DSAMP_ELEMENTINDEX] = 0;
		sampler[D3DSAMP_DMAPOFFSET] = 0;
	}
	m_pPixelShader = 0;
	m_pVertexShader = 0;
}

namespace
{
	void SlDisplayCapture_ReleaseSurfaces();
}

// The device reset: when no other thread holds the device, everything bound is released, the default
// targets give up their surfaces and every listener its device objects. A successful reset takes the new
// back buffer (and its size) for the default targets and lets the listeners make their objects again;
// the query comes back too. Either way the buffers in the context's lists are told. When the device was
// busy, the value stays set and no primitive is submitted.
void SlDisplay_Platform::ResetDevice(SlRenderContext& context)
{
	// (the frame captures' default pool surface would fail the reset: made again at the next capture)
	SlDisplayCapture_ReleaseSurfaces();
	SlHdr::Release();
	SlDebugPrintfNoLevel("SlDisplay_Platform::ResetDevice...");
	SlFrameProfile_DeviceReset();
	if (!g_SlRenderer_DeviceSemaphore.Wait(0))
	{
		g_SlDisplay_Platform_resetting = 1;
		return;
	}
	SlDisplay_ReleaseDeviceResources();
	if (g_SlDisplay_EventQuery != 0)
	{
		g_SlDisplay_EventQuery->Release();
		g_SlDisplay_EventQuery = 0;
	}
	SlDisplayWatch_Release();
	SlRenderTarget none;
	SlRenderer::SetRenderTarget(context, none, 0, 0);
	for (unsigned int stage = 0; stage < 8; ++stage)
	{
		context.m_pDevice->SetTexture(stage, 0);
		context.m_stageTextures[stage] = 0;
	}
	context.m_pDevice->SetIndices(0);
	for (unsigned int stream = 0; stream < 16; ++stream)
	{
		context.m_pDevice->SetStreamSource(stream, 0, 0, 0);
	}
	context.m_pDevice->SetVertexDeclaration(0);
	context.m_pDevice->SetVertexShader(0);
	context.m_pDevice->SetPixelShader(0);
	SlTexture_Platform& colour = g_SlDefaultColourTarget->m_platform;
	if (colour.m_pTexture != 0)
	{
		colour.m_pTexture->Release();
	}
	colour.m_pTexture = 0;
	if (colour.m_pSurface != 0)
	{
		colour.m_pSurface->Release();
	}
	colour.m_pSurface = 0;
	if (colour.m_pSurfaceC != 0)
	{
		colour.m_pSurfaceC->Release();
	}
	colour.m_pSurfaceC = 0;
	if (g_SlDefaultDepthTarget.Get() != 0)
	{
		SlTexture_Platform& depth = g_SlDefaultDepthTarget->m_platform;
		if (depth.m_pTexture != 0)
		{
			depth.m_pTexture->Release();
		}
		depth.m_pTexture = 0;
		if (depth.m_pSurface != 0)
		{
			depth.m_pSurface->Release();
		}
		depth.m_pSurface = 0;
		if (depth.m_pSurfaceC != 0)
		{
			depth.m_pSurfaceC->Release();
		}
		depth.m_pSurfaceC = 0;
	}
	SlRenderDevice_LoseResources(&context);
	IDirect3DDevice9* const device = g_SlDisplay_D3DDevice;
	SlHdr::BeforeReset(device, g_SlDisplay_Platform_presentParams);  // not in the original
	device->Reset(&g_SlDisplay_Platform_presentParams);
	if (!SlHdr::AfterReset(device))
	{
		SlHdr::BeforeReset(device, g_SlDisplay_Platform_presentParams);
		device->Reset(&g_SlDisplay_Platform_presentParams);
	}
	const HRESULT result = g_SlDisplay_D3DDevice->TestCooperativeLevel();
	context.ResetStateCache();
	if (g_SlDisplay_Platform_presentParams.EnableAutoDepthStencil == 0)
	{
		context.m_renderStates[D3DRS_ZENABLE] = D3DZB_FALSE;
	}
	if (result == D3D_OK)
	{
		IDirect3DSurface9* backBuffer;
		g_SlDisplay_D3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer);
		backBuffer = SlHdr::TakeTarget(g_SlDisplay_D3DDevice, backBuffer);  // not in the original
		g_SlDefaultColourTarget->m_platform.SetSurface(backBuffer);
		D3DSURFACE_DESC description;
		backBuffer->GetDesc(&description);
		backBuffer->Release();
		SlTexture* const depth = g_SlDefaultDepthTarget.Get();
		if (depth != 0)
		{
			depth->m_width = description.Width;
			depth->m_height = description.Height;
			depth->m_depth = 1;
			depth->m_arraySize = 1;
			depth->m_format = g_SlRenderer_deferredShading != 0 ? kFormat_Depth10 : kFormat_Depth8;
			depth->m_cubeMap = 0;
			const unsigned int format = depth->m_platform.m_pOwner->m_format;
			if (format == kFormat_Depth8 || format == kFormat_Depth9 || format == kFormat_Depth10)
			{
				depth->m_platform.m_pool = D3DPOOL_DEFAULT;
				depth->m_platform.m_usage = D3DUSAGE_DEPTHSTENCIL;
			}
			else
			{
				depth->m_platform.m_pool = D3DPOOL_MANAGED;
				depth->m_platform.m_usage = 0;
			}
			SlTexturePlatform_CreateDeviceTexture(&depth->m_platform, &context);
		}
		SlRenderer_Platform::ms_iRenderTargetSize[0] = description.Width;
		SlRenderer_Platform::ms_iRenderTargetSize[1] = description.Height;
		SlRenderDevice_RestoreResources(&context);
		SlDebugPrintfNoLevel("SlDisplay_Platform::ResetDevice... Successfull!\n");
		g_SlDisplay_D3DDevice->CreateQuery(D3DQUERYTYPE_EVENT, &g_SlDisplay_EventQuery);
	}
	else
	{
		SlDebugPrintfNoLevel("SlDisplay_Platform::ResetDevice... failed\n");
	}
	for (int bank = 0; bank < 2; ++bank)
	{
		for (ISlRenderBufferCB* buffer = context.m_pQueuedFirst[bank]; buffer != 0; buffer = buffer->m_pNextQueued)
		{
			buffer->cb_Present_DeviceReset(context);
		}
	}
	g_SlDisplay_Platform_resetting = 0;
	g_SlRenderer_DeviceSemaphore.Signal();
}

// Not from the original game: frame capture (SlDisplayCapture.h).
namespace
{
	struct SlDisplayCaptureTag
	{
		__int64 m_counter;
		unsigned int m_tick;
		float m_alpha;
		unsigned int m_renderOnly;
	};
	struct SlDisplayCaptureRequest
	{
		char m_folder[MAX_PATH];
		unsigned int m_frames;
	};
	struct SlDisplayCaptureFrame
	{
		SlDisplayCaptureTag m_tag;
		__int64 m_presentCounter;
		unsigned char* m_pPixels;  // 32-bit BGRX rows, top first
	};
	const unsigned int kSlDisplayCapture_MaxFrames = 6000;
	SlDisplayCaptureTag g_SlDisplayCapture_tag;  // render thread: the frame being rendered
	SlDisplayCaptureRequest g_SlDisplayCapture_request;
	SlDisplayCaptureFrame g_SlDisplayCapture_frames[kSlDisplayCapture_MaxFrames];
	unsigned int g_SlDisplayCapture_taken;
	unsigned int g_SlDisplayCapture_width;
	unsigned int g_SlDisplayCapture_height;
	unsigned int g_SlDisplayCapture_backWidth;  // the back buffer's size (the frames' unless SART_CAPTURE_WIDTH)
	unsigned int g_SlDisplayCapture_backHeight;
	IDirect3DSurface9* g_SlDisplayCapture_resolved;  // a plain copy of the back buffer (it may be multisampled)
	IDirect3DSurface9* g_SlDisplayCapture_system;  // its system-memory copy, to read
	volatile LONG g_SlDisplayCapture_busy;  // 1 from the request until the files are written

	void SlDisplayCapture_TagTask(SlRenderContext&, void* payload)
	{
		g_SlDisplayCapture_tag = *static_cast<const SlDisplayCaptureTag*>(payload);
	}

	void SlDisplayCapture_ReleaseSurfaces()
	{
		if (g_SlDisplayCapture_resolved != 0)
		{
			g_SlDisplayCapture_resolved->Release();
			g_SlDisplayCapture_resolved = 0;
		}
		if (g_SlDisplayCapture_system != 0)
		{
			g_SlDisplayCapture_system->Release();
			g_SlDisplayCapture_system = 0;
		}
	}

	void SlDisplayCapture_WriteU32(FILE* file, unsigned int value)
	{
		fwrite(&value, 4, 1, file);
	}

	DWORD WINAPI SlDisplayCapture_Writer(void*)
	{
		const SlDisplayCaptureRequest& request = g_SlDisplayCapture_request;
		CreateDirectoryA(request.m_folder, 0);
		char path[MAX_PATH + 32];
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		_snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\frames.csv", request.m_folder);
		FILE* const csv = fopen(path, "w");
		if (csv != 0)
		{
			fprintf(csv, "frame,timeMs,presentMs,steps,alpha,renderOnly\n");
		}
		const unsigned int width = g_SlDisplayCapture_width;
		const unsigned int height = g_SlDisplayCapture_height;
		const unsigned int rowBytes = (width * 3 + 3) & ~3u;
		unsigned char* const row = static_cast<unsigned char*>(malloc(rowBytes));
		for (unsigned int i = 0; i < g_SlDisplayCapture_taken; ++i)
		{
			SlDisplayCaptureFrame& frame = g_SlDisplayCapture_frames[i];
			if (csv != 0)
			{
				const double scale = 1000.0 / static_cast<double>(frequency.QuadPart);
				fprintf(csv, "%u,%.3f,%.3f,%u,%.4f,%u\n", i, static_cast<double>(frame.m_tag.m_counter - g_SlDisplayCapture_frames[0].m_tag.m_counter) * scale,
					static_cast<double>(frame.m_presentCounter - g_SlDisplayCapture_frames[0].m_presentCounter) * scale, frame.m_tag.m_tick, frame.m_tag.m_alpha,
					frame.m_tag.m_renderOnly);
			}
			_snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\frame_%03u.bmp", request.m_folder, i);
			FILE* const bmp = row != 0 ? fopen(path, "wb") : 0;
			if (bmp != 0)
			{
				// a 24-bit bottom-up BMP
				fwrite("BM", 1, 2, bmp);
				SlDisplayCapture_WriteU32(bmp, 54 + rowBytes * height);
				SlDisplayCapture_WriteU32(bmp, 0);
				SlDisplayCapture_WriteU32(bmp, 54);
				SlDisplayCapture_WriteU32(bmp, 40);
				SlDisplayCapture_WriteU32(bmp, width);
				SlDisplayCapture_WriteU32(bmp, height);
				SlDisplayCapture_WriteU32(bmp, 1 | (24 << 16));
				SlDisplayCapture_WriteU32(bmp, 0);
				SlDisplayCapture_WriteU32(bmp, rowBytes * height);
				SlDisplayCapture_WriteU32(bmp, 2835);
				SlDisplayCapture_WriteU32(bmp, 2835);
				SlDisplayCapture_WriteU32(bmp, 0);
				SlDisplayCapture_WriteU32(bmp, 0);
				memset(row, 0, rowBytes);
				for (unsigned int y = height; y-- > 0;)
				{
					const unsigned char* const source = frame.m_pPixels + y * width * 4;
					for (unsigned int x = 0; x < width; ++x)
					{
						row[x * 3 + 0] = source[x * 4 + 0];
						row[x * 3 + 1] = source[x * 4 + 1];
						row[x * 3 + 2] = source[x * 4 + 2];
					}
					fwrite(row, 1, rowBytes, bmp);
				}
				fclose(bmp);
			}
			free(frame.m_pPixels);
			frame.m_pPixels = 0;
		}
		free(row);
		if (csv != 0)
		{
			fclose(csv);
		}
		g_SlDisplayCapture_taken = 0;
		InterlockedExchange(&g_SlDisplayCapture_busy, 0);
		return 0;
	}

	void SlDisplayCapture_BeginTask(SlRenderContext&, void* payload)
	{
		g_SlDisplayCapture_request = *static_cast<const SlDisplayCaptureRequest*>(payload);
		g_SlDisplayCapture_taken = 0;
	}

	// just before the present: copies the back buffer, and once the burst is complete hands it to the writer
	void SlDisplayCapture_Present(__int64 presentCounter)
	{
		SlDisplayCaptureRequest& request = g_SlDisplayCapture_request;
		if (request.m_frames == 0)
		{
			return;
		}
		IDirect3DDevice9* const device = g_SlDisplay_D3DDevice;
		IDirect3DSurface9* back = SlHdr::GetCaptured(device);
		bool taken = false;
		if (back != 0)
		{
			D3DSURFACE_DESC desc;
			back->GetDesc(&desc);
			if (g_SlDisplayCapture_taken == 0 || g_SlDisplayCapture_resolved == 0)
			{
				SlDisplayCapture_ReleaseSurfaces();
				g_SlDisplayCapture_backWidth = desc.Width;
				g_SlDisplayCapture_backHeight = desc.Height;
				g_SlDisplayCapture_width = desc.Width;
				g_SlDisplayCapture_height = desc.Height;
				// SART_CAPTURE_WIDTH: frames scaled down to that width, for long bursts at high resolutions
				const char* const widthText = getenv("SART_CAPTURE_WIDTH");
				const unsigned int scaledWidth = widthText != 0 ? static_cast<unsigned int>(atoi(widthText)) : 0u;
				if (scaledWidth >= 16 && scaledWidth < desc.Width)
				{
					g_SlDisplayCapture_width = scaledWidth;
					g_SlDisplayCapture_height = desc.Height * scaledWidth / desc.Width;
				}
				device->CreateRenderTarget(g_SlDisplayCapture_width, g_SlDisplayCapture_height, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_SlDisplayCapture_resolved, 0);
				device->CreateOffscreenPlainSurface(g_SlDisplayCapture_width, g_SlDisplayCapture_height, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &g_SlDisplayCapture_system, 0);
			}
			if (g_SlDisplayCapture_resolved != 0 && g_SlDisplayCapture_system != 0 && desc.Width == g_SlDisplayCapture_backWidth &&
				desc.Height == g_SlDisplayCapture_backHeight &&
				device->StretchRect(back, 0, g_SlDisplayCapture_resolved, 0, g_SlDisplayCapture_width != desc.Width ? D3DTEXF_LINEAR : D3DTEXF_NONE) == D3D_OK &&
				device->GetRenderTargetData(g_SlDisplayCapture_resolved, g_SlDisplayCapture_system) == D3D_OK)
			{
				D3DLOCKED_RECT locked;
				if (g_SlDisplayCapture_system->LockRect(&locked, 0, D3DLOCK_READONLY) == D3D_OK)
				{
					const unsigned int width = g_SlDisplayCapture_width;
					const unsigned int height = g_SlDisplayCapture_height;
					unsigned char* const pixels = static_cast<unsigned char*>(malloc(width * height * 4));
					if (pixels != 0)
					{
						for (unsigned int y = 0; y < height; ++y)
						{
							memcpy(pixels + y * width * 4, static_cast<const unsigned char*>(locked.pBits) + y * locked.Pitch, width * 4);
						}
						SlDisplayCaptureFrame& frame = g_SlDisplayCapture_frames[g_SlDisplayCapture_taken++];
						frame.m_tag = g_SlDisplayCapture_tag;
						frame.m_presentCounter = presentCounter;
						frame.m_pPixels = pixels;
						taken = true;
					}
					g_SlDisplayCapture_system->UnlockRect();
				}
			}
			back->Release();
		}
		if (!taken || g_SlDisplayCapture_taken >= request.m_frames)
		{
			// complete, or the copy failed (the burst ends with what it has)
			request.m_frames = 0;
			SlDisplayCapture_ReleaseSurfaces();
			HANDLE const writer = CreateThread(0, 0, SlDisplayCapture_Writer, 0, 0, 0);
			if (writer != 0)
			{
				CloseHandle(writer);
			}
			else
			{
				InterlockedExchange(&g_SlDisplayCapture_busy, 0);
			}
		}
	}
}

void SlDisplay_CaptureFinish()
{
	if (g_SlDisplayCapture_request.m_frames != 0)
	{
		Sleep(250);  // the render thread presents what it was handed
		g_SlDisplayCapture_request.m_frames = 0;
		SlDisplayCapture_Writer(0);
	}
}

void SlDisplay_CaptureTag(__int64 counter, unsigned int tick, float alpha, unsigned int renderOnly)
{
	SlDisplayCaptureTag tag;
	tag.m_counter = counter;
	tag.m_tick = tick;
	tag.m_alpha = alpha;
	tag.m_renderOnly = renderOnly;
	SlRenderer::QueueFunctionTask(&SlDisplayCapture_TagTask, &tag, sizeof(tag));
}

void SlDisplay_CaptureBegin(const char* folder, unsigned int frames)
{
	if (InterlockedCompareExchange(&g_SlDisplayCapture_busy, 1, 0) != 0)
	{
		return;
	}
	SlDisplayCaptureRequest request;
	memset(&request, 0, sizeof(request));
	strncpy_s(request.m_folder, sizeof(request.m_folder), folder, _TRUNCATE);
	request.m_frames = frames == 0 ? 1 : (frames > kSlDisplayCapture_MaxFrames ? kSlDisplayCapture_MaxFrames : frames);
	SlRenderer::QueueFunctionTask(&SlDisplayCapture_BeginTask, &request, sizeof(request));
}

unsigned int SlDisplay_CaptureBusy()
{
	return g_SlDisplayCapture_busy != 0 ? 1u : 0u;
}

// The present: the original waited, without vsync, for a sixtieth of a second since the last one. A device that was
// lost or could not be reset gets another try, a pending window size resets it. Afterwards the back buffer
// is taken again, the buffers of the finished frame are completed, and every sampler state is sent again
// (the old state is compared with its complement) as the device may have lost them.
void SlDisplay_Platform_Present(SlRenderContext& context, void* data)
{
	const SlPresentParams* const params = static_cast<const SlPresentParams*>(data);
	if (context.m_deviceLost != 0 || SlDisplay_Platform_SimulatedLoss() != 0)
	{
		SlDisplay_Platform::ResetLostDevice(context);
	}
	else if (SlHdr::HasChanged(g_SlDisplay_D3DDevice))  // not in the original
	{
		SlDisplay_Platform::ResetDevice(context);
	}
	if (g_SlDisplay_Platform_WindowClosed == 0)
	{
		if (g_SlDisplay_Platform_resetting != 0)
		{
			SlDisplay_Platform::ResetDevice(context);
		}
		else
		{
			QueryPerformanceCounter(&g_SlDisplay_Platform_counterNow);
			// (no wait here: the original waited 1/60 s since the last present without vsync; the main thread built the
			// frame on the frame cap's schedule)
			SlFrameProfile_PresentBegin();
			SlHdr::Present(context);  // not in the original
			SlDisplayCapture_Present(g_SlDisplay_Platform_counterNow.QuadPart);
			SlDisplayWatch_Present(g_SlDisplay_D3DDevice, g_SlDisplay_Platform_counterNow.QuadPart, g_SlDisplayCapture_tag.m_tick,
				g_SlDisplayCapture_tag.m_alpha, g_SlDisplayCapture_tag.m_renderOnly);
			const HWND window = params != 0 ? static_cast<HWND>(params->m_hDestWindow) : 0;
			SlFrameLatency_BeforePresent(g_SlDisplay_D3DDevice);
			if (g_SlDisplay_D3DDevice->Present(0, 0, window, 0) == D3DERR_DEVICELOST)
			{
				SlDisplay_Platform::ResetLostDevice(context);
			}
			SlFrameProfile_PresentEnd();
			if (g_SlDisplay_ResizePending != 0)
			{
				if (g_SlDisplay_PendingWidth * g_SlDisplay_PendingHeight != 0)
				{
					g_SlDisplay_Platform_presentParams.BackBufferWidth = g_SlDisplay_PendingWidth;
					g_SlDisplay_Platform_presentParams.BackBufferHeight = g_SlDisplay_PendingHeight;
					if (g_SlDisplay_Platform_presentParams.Windowed == 0)
					{
						g_SlDisplay_Platform_presentParams.FullScreen_RefreshRateInHz =
							SlDisplay_Platform_FullScreenRefresh(g_SlDisplay_Platform_adapter, g_SlDisplay_PendingWidth, g_SlDisplay_PendingHeight);
					}
					SlDisplay_Platform::ResetDevice(context);
				}
				g_SlDisplay_ResizePending = 0;
			}
		}
	}
	SlFrameLatency_AfterPresent();
	IDirect3DSurface9* backBuffer = 0;
	g_SlDisplay_D3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer);
	backBuffer = SlHdr::TakeTarget(g_SlDisplay_D3DDevice, backBuffer);  // not in the original
	// only the surface swapped (Present does not call SetSurface): the old one released, the new one referenced
	// guessed names: the slot and the new surface are held across the old one's Release
	SlTexture_Platform& target = g_SlDefaultColourTarget->m_platform;
	IDirect3DSurface9* const surface = backBuffer;
	if (target.m_pSurface != 0)
	{
		target.m_pSurface->Release();
	}
	target.m_pSurface = surface;
	if (surface != 0)
	{
		surface->AddRef();
	}
	if (backBuffer != 0)
	{
		backBuffer->Release();
	}
	if (params == 0 || params->m_flip != 0)
	{
		++context.m_frame;
		SlRenderList_Complete(context, context.m_frame & 1);
	}
	for (unsigned int stage = 0; stage < 8; ++stage)
	{
		const SlSamplerStateBlock words = context.m_samplerBits[stage];
		context.m_samplerBits[stage].m_values[0] = ~words.m_values[0];
		context.m_samplerBits[stage].m_values[1] = ~words.m_values[1];
		SlSampler_Platform_Set(context, stage, &words, SlResPtr<SlTexture>());
	}
	context.m_vertexConstantsSet = 0;
	context.m_pixelConstantsSet = 0;
}

// The device: given by the caller (its present parameters are read back) or made on the adapter asked for,
// with the context's caps either way. The default targets are made here: the depth target only when asked,
// and a 640x480 format 10 probe says whether that depth format can be used (unless "nointz" says not). The
// default colour target has no device object of its own to restore, and neither has the depth target. The
// reset that follows gives them the back buffer's surfaces.
namespace
{
	// not from the original game (which always asked for 60 Hz): the full screen refresh rate for a back buffer of
	// width x height on the adapter. Only a rate the adapter offers at that size is given: the one asked for
	// (g_SlDisplay_FullScreenRefresh), else the desktop's current rate, else the fastest offered up to the desktop's;
	// 0 (D3D9's default) when none is offered. D3D9's own default is often 60 Hz, whatever the desktop runs at.
	unsigned int SlDisplay_Platform_FullScreenRefresh(unsigned int adapter, unsigned int width, unsigned int height)
	{
		if (g_SlDisplay_D3D == 0)
		{
			return 0;
		}
		D3DDISPLAYMODE desktop;
		if (FAILED(g_SlDisplay_D3D->GetAdapterDisplayMode(adapter, &desktop)))
		{
			desktop.RefreshRate = 0;
		}
		unsigned int asked = 0;
		unsigned int best = 0;
		const UINT count = g_SlDisplay_D3D->GetAdapterModeCount(adapter, D3DFMT_X8R8G8B8);
		for (UINT i = 0; i < count; i++)
		{
			D3DDISPLAYMODE mode;
			if (FAILED(g_SlDisplay_D3D->EnumAdapterModes(adapter, D3DFMT_X8R8G8B8, i, &mode)) || mode.Width != width ||
				mode.Height != height)
			{
				continue;
			}
			if (mode.RefreshRate == g_SlDisplay_FullScreenRefresh)
			{
				asked = mode.RefreshRate;
			}
			if ((desktop.RefreshRate == 0 || mode.RefreshRate <= desktop.RefreshRate) && mode.RefreshRate > best)
			{
				best = mode.RefreshRate;
			}
		}
		return asked != 0 ? asked : best;
	}
}

void SlRenderContext::CreateDevice(const SlDisplayInitParams& display)
{
	g_SlRenderer_DeviceSemaphore.Create(1, 1);
	if (display.m_pD3D != 0)
	{
		g_SlDisplay_D3D = display.m_pD3D;
		g_SlDisplay_D3D->AddRef();
	}
	else
	{
		// not in the original game: DXVK's Direct3D 9 on Vulkan when asked for, the system's when Vulkan can't be used
		g_SlDisplay_D3D = g_SlDisplay_Vulkan != 0 ? SlDxvk_Direct3DCreate9(g_SlDisplay_VulkanResizableBar != 0, display.m_fullScreen != 0) : 0;
		g_SlDisplay_VulkanUsed = g_SlDisplay_D3D != 0;
		if (g_SlDisplay_D3D == 0)
		{
			g_SlDisplay_D3D = Direct3DCreate9(D3D_SDK_VERSION);
		}
	}
	// SlDeviceCaps is D3DCAPS9 for what is read of it
	D3DCAPS9* const caps = reinterpret_cast<D3DCAPS9*>(&m_caps);
	if (display.m_pDevice == 0 && g_SlDisplay_D3D != 0)
	{
		memset(&m_caps, 0, sizeof(m_caps));
		g_SlDisplay_D3D->GetDeviceCaps(0, D3DDEVTYPE_HAL, caps);
		const float aspect = static_cast<float>(static_cast<unsigned int>(display.m_width)) / static_cast<float>(static_cast<unsigned int>(display.m_height));
		g_SlDisplay_isWidescreen = aspect >= static_cast<double>(1.7677778f) && aspect <= static_cast<double>(1.7877778f);
		memset(&g_SlDisplay_Platform_presentParams, 0, sizeof(g_SlDisplay_Platform_presentParams));
		g_SlDisplay_Platform_presentParams.BackBufferFormat = D3DFMT_X8R8G8B8;
		g_SlDisplay_Platform_presentParams.BackBufferCount = 1;
		g_SlDisplay_Platform_presentParams.EnableAutoDepthStencil = 0;
		g_SlDisplay_Platform_presentParams.SwapEffect = D3DSWAPEFFECT_DISCARD;
		g_SlDisplay_Platform_presentParams.Windowed = display.m_fullScreen == 0;
		g_SlDisplay_Platform_presentParams.BackBufferWidth = display.m_width;
		g_SlDisplay_Platform_presentParams.BackBufferHeight = display.m_height;
		g_SlDisplay_Platform_presentParams.PresentationInterval = display.m_presentInterval == 0 ? D3DPRESENT_INTERVAL_IMMEDIATE : 1u << (display.m_presentInterval - 1);
		if (display.m_fullScreen != 0)
		{
			g_SlDisplay_Platform_presentParams.hDeviceWindow = static_cast<HWND>(display.m_window);
			g_SlDisplay_Platform_presentParams.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
		}
		else if (g_SlDisplay_Platform_presentParams.PresentationInterval > D3DPRESENT_INTERVAL_ONE)
		{
			g_SlDisplay_Platform_presentParams.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
		}
		if (display.m_vsync == 0)
		{
			g_SlDisplay_Platform_presentParams.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
		}
		unsigned int adapter = 0;
		for (unsigned int i = 0; i < g_SlDisplay_D3D->GetAdapterCount(); ++i)
		{
			D3DADAPTER_IDENTIFIER9 identifier;
			if (g_SlDisplay_D3D->GetAdapterIdentifier(i, 0, &identifier) == D3D_OK && identifier.DeviceIdentifier == display.m_adapterIdentifier)
			{
				adapter = i;
				break;
			}
		}
		g_SlDisplay_Platform_adapter = adapter;
		if (display.m_fullScreen != 0)
		{
			g_SlDisplay_Platform_presentParams.FullScreen_RefreshRateInHz =
				SlDisplay_Platform_FullScreenRefresh(adapter, display.m_width, display.m_height);
		}
		DWORD behaviour = (m_caps.m_devCaps & D3DDEVCAPS_PUREDEVICE) != 0
			? D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE
			: D3DCREATE_HARDWARE_VERTEXPROCESSING;
		// not in the original game: the loading threads make textures and buffers while the render thread draws. The
		// system's Direct3D 9 drivers allow that; DXVK's device locks its calls only when asked to
		if (g_SlDisplay_VulkanUsed != 0)
		{
			behaviour |= D3DCREATE_MULTITHREADED;
		}
		SlHdr::Prepare(g_SlDisplay_D3D);  // not in the original (the reset below chooses the back buffer's format)
		g_SlDisplay_D3D->CreateDevice(adapter, D3DDEVTYPE_HAL, static_cast<HWND>(display.m_window), behaviour, &g_SlDisplay_Platform_presentParams, &g_SlDisplay_D3DDevice);
		// not in the original game: the render probe of a benchmark run (SART_RENDER_PROBE)
		SlRenderProbe_Attach(g_SlDisplay_D3DDevice);
	}
	else
	{
		g_SlDisplay_D3DDevice = display.m_pDevice;
		g_SlDisplay_D3DDevice->AddRef();
		IDirect3DSwapChain9* swapChain;
		g_SlDisplay_D3DDevice->GetSwapChain(0, &swapChain);
		swapChain->GetPresentParameters(&g_SlDisplay_Platform_presentParams);
		memset(&m_caps, 0, sizeof(m_caps));
		g_SlDisplay_D3DDevice->GetDeviceCaps(caps);
	}
	m_pDevice = g_SlDisplay_D3DDevice;
	m_deviceLost = 0;
	g_SlDefaultColourTarget = SlTexture_Create();
	if (display.m_depthTarget != 0)
	{
		g_SlDefaultDepthTarget = SlTexture_Create();
	}
	if (display.m_noIntZ != 0)
	{
		g_SlRenderer_deferredShading = 0;
	}
	else
	{
		const SlResPtr<SlTexture> probe = SlTexture_Create();
		SlTextureCreationParams params;
		params.m_usage = 0;
		params.m_pool = 1;
		params.m_width = 640;
		params.m_height = 480;
		params.m_depth = 1;
		params.m_format = kFormat_Depth10;
		params.m_arraySize = 1;
		params.m_renderTarget = 0;
		params.m_ownsSurface = 0;
		params.m_cubeMap = 0;
		params.m_compressed = 0;
		params.m_creationFlags = 0;
		SlTexture* const texture = probe.Get();
		if (texture != 0)
		{
			texture->m_width = 640;
			texture->m_height = 480;
			texture->m_depth = 1;
			texture->m_format = kFormat_Depth10;
			texture->m_arraySize = 1;
			texture->m_cubeMap = 0;
			texture->m_platform.Create(*this, &params);
			if (texture->m_platform.m_pTexture == 0)
			{
				g_SlRenderer_deferredShading = 0;
			}
		}
	}
	SlRenderDevice_UnregisterResource(&g_SlDefaultColourTarget->m_platform);
	if (g_SlDefaultDepthTarget.Get() != 0)
	{
		SlRenderDevice_UnregisterResource(&g_SlDefaultDepthTarget->m_platform);
	}
	SlDisplay_Platform::ResetDevice(*this);
}

void SlScene_QueuePrimFlush()
{
	SlRenderer::QueueFunctionTask(&SlScene_FlushPrims, 0, 0);
}

// the device held (the first holder waits for it) or let go (the last releases it)
void SlRenderer_LockDevice(int lock)
{
	if (lock == 0)
	{
		if (g_SlRenderer_LockCount.Decrement() == 0)
		{
			g_SlRenderer_DeviceSemaphore.Signal();
		}
		return;
	}
	if (g_SlRenderer_LockCount.Increment() == 1)
	{
		g_SlRenderer_DeviceSemaphore.Wait(INFINITE);
	}
}

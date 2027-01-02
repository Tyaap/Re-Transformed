#include "SlHdr.h"
#include "SlHdrCurve.h"
#include "SlDisplay_Platform.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "ExternalLibraries/dxvk/SlDxvk.h"
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <stdlib.h>

unsigned int SlHdr::s_output = kSlHdr_Auto;
unsigned int SlHdr::s_peak = 0;
unsigned int SlHdr::s_white = 200;
unsigned int SlHdr::s_hudWhite = 200;
unsigned int SlHdr::s_used = kSlHdr_Off;
float SlHdr::s_usedPeak = 1000.0f;
unsigned int SlHdr::s_statFrames = 0;

namespace
{
	const float kDefaultPeak = 1000.0f;  // of a screen that reports none
	enum { kStagePicture = 13, kStageScene = 14 };

	IDirect3DTexture9* g_picture = 0;  // what the game draws to
	IDirect3DTexture9* g_scene = 0;    // the scenes as they were before the HUD; black where there is none
	unsigned int g_width = 0;
	unsigned int g_height = 0;
	IDirect3DPixelShader9* g_program = 0;
	int g_broken = 0;     // it can't be used: an ordinary picture until the game is started again
	int g_sceneKept = 0;  // since the last present
	unsigned int g_format = kSlHdr_Off;  // the kind the back buffer was last made for

	// Test runs: SART_HDRTEST=1 does all of it but shows an ordinary picture, what is above white cut off, on any screen;
	// 2 the same with each second frame's scene made as without HDR, to compare the two
	int GetTest()
	{
		static const int s_test = getenv("SART_HDRTEST") != 0 ? atoi(getenv("SART_HDRTEST")) : 0;
		return s_test;
	}

	// r: the picture's units in nits; g: 1 HDR10, 2 scRGB, 0 the test's
	const char kSource[] =
		"float4 output : register(c0);\n"
		"sampler2D picture : register(s13);\n"
		"sampler2D scene : register(s14);\n"
		"float4 main(float2 uv : TEXCOORD0, float2 pixel : VPOS) : COLOR\n"
		"{\n"
		"	float3 c = max(tex2D(picture, uv).rgb, 0);\n"
		// (what the HUD adds to the scene by light)
		"	c = min(c, max(tex2D(scene, uv).rgb, 1));\n"
		"	if (output.g == 0) return float4(saturate(c), 1);\n"
		"	float3 nits = pow(c, 2.2) * output.r;\n"
		"	if (output.g == 2) return float4(nits / 80, 1);\n"
		"	float3 wide = float3(dot(nits, float3(0.627404, 0.329283, 0.043313)), dot(nits, float3(0.069097, 0.919541, 0.011362)),\n"
		"		dot(nits, float3(0.016391, 0.088013, 0.895595)));\n"
		"	float3 y = pow(saturate(wide / 10000), 0.1593017578125);\n"
		"	float3 pq = pow((0.8359375 + 18.8515625 * y) / (1 + 18.6875 * y), 78.84375);\n"
		"	float noise = frac(52.9829189 * frac(dot(floor(pixel), float2(0.06711056, 0.00583715)))) - 0.5;\n"
		"	return float4(pq + (c > 0 ? noise : 0) * (0.998 / 1023), 1);\n"
		"}\n";

	template <class T> void Release(T*& object)
	{
		if (object != 0)
		{
			object->Release();
			object = 0;
		}
	}

	bool MakeProgram(IDirect3DDevice9* device)
	{
		if (g_program != 0)
		{
			return true;
		}
		ID3DBlob* code = 0;
		ID3DBlob* errors = 0;
		if (D3DCompile(kSource, sizeof(kSource) - 1, 0, 0, 0, "main", "ps_3_0", 0, 0, &code, &errors) != S_OK ||
			device->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()), &g_program) != D3D_OK)
		{
			g_program = 0;
			OutputDebugStringA(errors != 0 ? static_cast<const char*>(errors->GetBufferPointer()) : "SlHdr: no program\n");
		}
		Release(errors);
		Release(code);
		return g_program != 0;
	}

	// the kind the screen can show now, of those asked for
	unsigned int Choose(IDirect3DDevice9* device)
	{
		if (!SlHdr::IsChosen() || device == 0)
		{
			return kSlHdr_Off;
		}
		if (GetTest() != 0)
		{
			return kSlHdr_Hdr10;
		}
		// (automatic: HDR10, half the memory of scRGB; the other where the screen has only that)
		const bool first = SlHdr::s_output != kSlHdr_ScRgb && SlDxvk_IsHdrSupported(device, false);
		const bool second = SlHdr::s_output != kSlHdr_Hdr10 && !first && SlDxvk_IsHdrSupported(device, true);
		return first ? kSlHdr_Hdr10 : second ? kSlHdr_ScRgb : kSlHdr_Off;
	}

	const D3DRENDERSTATETYPE kStates[] = { D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
		D3DRS_ALPHABLENDENABLE, D3DRS_CULLMODE, D3DRS_FILLMODE, D3DRS_COLORWRITEENABLE, D3DRS_SRGBWRITEENABLE, D3DRS_SCISSORTESTENABLE };
	const DWORD kValues[] = { D3DZB_FALSE, FALSE, FALSE, FALSE, FALSE, D3DCULL_NONE, D3DFILL_SOLID, 0xF, FALSE, FALSE };
	const unsigned int kStateCount = sizeof(kStates) / sizeof(kStates[0]);
}

bool SlHdr::IsChosen()
{
	return s_output != kSlHdr_Off && g_broken == 0 && g_SlDisplay_VulkanUsed != 0;
}

bool SlHdr::IsOn()
{
	return s_used != kSlHdr_Off && (GetTest() != 2 || (s_statFrames & 1) == 0);
}

float SlHdr::GetSceneScale()
{
	return powf(static_cast<float>(s_white) / static_cast<float>(s_hudWhite), 1.0f / 2.2f);
}

float SlHdr::GetPeak()
{
	const float peak = s_usedPeak / static_cast<float>(s_white);
	return peak > 1.0f ? peak : 1.0f;
}

void SlHdr::Prepare(IDirect3D9* d3d)
{
	if (IsChosen())
	{
		SlDxvk_UnlockHdrFormats(d3d);
	}
}

void SlHdr::BeforeReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS& params)
{
	Release();
	s_used = Choose(device);
	g_format = s_used;
	params.BackBufferFormat = s_used == kSlHdr_Off || GetTest() != 0 ? D3DFMT_X8R8G8B8 : s_used == kSlHdr_ScRgb ? D3DFMT_A16B16G16R16F : D3DFMT_A2B10G10R10;
}

bool SlHdr::AfterReset(IDirect3DDevice9* device)
{
	if (s_output == kSlHdr_Off || g_SlDisplay_VulkanUsed == 0)
	{
		return true;
	}
	s_usedPeak = s_peak != 0 ? static_cast<float>(s_peak) : GetTest() != 0 ? 0.0f : SlDxvk_GetHdrPeak(device);
	s_usedPeak = s_usedPeak >= 100.0f ? s_usedPeak : kDefaultPeak;
	if (GetTest() != 0)
	{
		return true;
	}
	if (SlDxvk_SetHdr(device, s_used == kSlHdr_Hdr10, s_used == kSlHdr_ScRgb, s_usedPeak))
	{
		return true;
	}
	g_broken = s_used != kSlHdr_Off;  // (refused: an ordinary picture)
	return g_broken == 0;
}

bool SlHdr::HasChanged(IDirect3DDevice9* device)
{
	static DWORD s_last = 0;
	const DWORD now = GetTickCount();
	if (s_output == kSlHdr_Off || g_SlDisplay_VulkanUsed == 0 || now - s_last < 1000)
	{
		return false;
	}
	s_last = now;
	return Choose(device) != g_format;
}

void SlHdr::Release()
{
	::Release(g_picture);
	::Release(g_scene);
	g_width = 0;
	g_height = 0;
	g_sceneKept = 0;
}

IDirect3DSurface9* SlHdr::TakeTarget(IDirect3DDevice9* device, IDirect3DSurface9* back)
{
	if (s_used == kSlHdr_Off || back == 0)
	{
		return back;
	}
	D3DSURFACE_DESC size;
	back->GetDesc(&size);
	if (g_picture == 0 || g_width != size.Width || g_height != size.Height)
	{
		Release();
		if (!MakeProgram(device) ||
			device->CreateTexture(size.Width, size.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &g_picture, 0) != D3D_OK ||
			device->CreateTexture(size.Width, size.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &g_scene, 0) != D3D_OK)
		{
			Release();
			g_broken = 1;  // (HasChanged then asks for the reset that puts the ordinary back buffer back)
			s_used = kSlHdr_Off;
			return back;
		}
		g_width = size.Width;
		g_height = size.Height;
		IDirect3DSurface9* scene = 0;
		g_scene->GetSurfaceLevel(0, &scene);
		device->ColorFill(scene, 0, 0);
		scene->Release();
	}
	IDirect3DSurface9* surface = 0;
	if (g_picture->GetSurfaceLevel(0, &surface) != D3D_OK)
	{
		return back;
	}
	back->Release();
	return surface;
}

IDirect3DSurface9* SlHdr::GetCaptured(IDirect3DDevice9* device)
{
	IDirect3DSurface9* surface = 0;
	if (s_used != kSlHdr_Off && GetTest() == 0 && g_picture != 0)
	{
		return g_picture->GetSurfaceLevel(0, &surface) == D3D_OK ? surface : 0;
	}
	return device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &surface) == D3D_OK ? surface : 0;
}

void SlHdr::KeepScene(SlRenderContext& context, IDirect3DSurface9* output, const SlViewport& viewport)
{
	IDirect3DSurface9* picture = 0;
	if (s_used == kSlHdr_Off || g_picture == 0 || output == 0 || g_picture->GetSurfaceLevel(0, &picture) != D3D_OK)
	{
		return;
	}
	picture->Release();
	IDirect3DSurface9* scene = 0;
	if (output != picture || g_scene->GetSurfaceLevel(0, &scene) != D3D_OK)
	{
		return;
	}
	const RECT view = { viewport.m_x, viewport.m_y, viewport.m_x + viewport.m_width, viewport.m_y + viewport.m_height };
	context.m_pDevice->StretchRect(picture, &view, scene, &view, D3DTEXF_NONE);
	scene->Release();
	g_sceneKept = 1;
}

void SlHdr::Present(SlRenderContext& context)
{
	IDirect3DDevice9* const device = context.m_pDevice;
	IDirect3DSurface9* back = 0;
	if (s_used == kSlHdr_Off || g_picture == 0 || device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back) != D3D_OK)
	{
		return;
	}
	++s_statFrames;
	IDirect3DSurface9* targets[4] = { 0, 0, 0, 0 };
	for (DWORD i = 0; i < 4; ++i)
	{
		if (device->GetRenderTarget(i, &targets[i]) != D3D_OK)
		{
			targets[i] = 0;
		}
	}
	IDirect3DSurface9* depth = 0;
	if (device->GetDepthStencilSurface(&depth) != D3D_OK)
	{
		depth = 0;
	}
	D3DVIEWPORT9 viewport;
	device->GetViewport(&viewport);
	RECT scissor;
	device->GetScissorRect(&scissor);

	device->BeginScene();
	device->SetRenderTarget(0, back);
	for (DWORD i = 1; i < 4; ++i)
	{
		if (targets[i] != 0)
		{
			device->SetRenderTarget(i, 0);
		}
	}
	device->SetDepthStencilSurface(0);
	for (unsigned int i = 0; i < kStateCount; ++i)
	{
		device->SetRenderState(kStates[i], kValues[i]);
	}
	IDirect3DTexture9* const textures[2] = { g_picture, g_scene };
	for (DWORD i = 0; i < 2; ++i)
	{
		const DWORD stage = kStagePicture + i;
		device->SetTexture(stage, textures[i]);
		device->SetSamplerState(stage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		device->SetSamplerState(stage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		device->SetSamplerState(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		device->SetSamplerState(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, 0);
	}
	const float output[4] = { static_cast<float>(s_hudWhite), GetTest() != 0 ? 0.0f : s_used == kSlHdr_ScRgb ? 2.0f : 1.0f, 0.0f, 0.0f };
	device->SetVertexShader(0);
	device->SetPixelShader(g_program);
	device->SetPixelShaderConstantF(0, output, 1);
	device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
	struct Vertex
	{
		float x, y, z, w, u, v;
	};
	const float right = static_cast<float>(g_width) - 0.5f;
	const float bottom = static_cast<float>(g_height) - 0.5f;
	const Vertex quad[4] = {
		{ -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f },
		{ right, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f },
		{ -0.5f, bottom, 0.0f, 1.0f, 0.0f, 1.0f },
		{ right, bottom, 0.0f, 1.0f, 1.0f, 1.0f } };
	device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
	device->EndScene();

	// what the engine had (its draws set their declaration, streams and constants themselves)
	device->SetTexture(kStagePicture, 0);
	device->SetTexture(kStageScene, 0);
	device->SetVertexShader(context.m_pVertexShader);
	device->SetPixelShader(context.m_pPixelShader);
	for (unsigned int i = 0; i < kStateCount; ++i)
	{
		device->SetRenderState(kStates[i], context.m_renderStates[kStates[i]]);
	}
	for (DWORD i = 0; i < 4; ++i)
	{
		if (i == 0 || targets[i] != 0)
		{
			device->SetRenderTarget(i, targets[i]);
		}
		::Release(targets[i]);
	}
	device->SetDepthStencilSurface(depth);
	::Release(depth);
	device->SetViewport(&viewport);
	device->SetScissorRect(&scissor);
	back->Release();

	if (g_sceneKept != 0)
	{
		IDirect3DSurface9* scene = 0;
		g_scene->GetSurfaceLevel(0, &scene);
		device->ColorFill(scene, 0, 0);
		scene->Release();
		g_sceneKept = 0;
	}
}

// Not from the original game: the render thread probe (SlRenderProbe.h).
#include <windows.h>
#include <d3d9.h>
#include <intrin.h>
#include <stdio.h>
#include <string.h>
#include "SlRenderProbe.h"

namespace
{
	enum Api
	{
		kApi_Clear, kApi_SetTransform, kApi_SetViewport, kApi_SetRenderState, kApi_SetTexture, kApi_SetTextureStageState,
		kApi_SetSamplerState, kApi_SetScissorRect, kApi_DrawPrimitive, kApi_DrawIndexedPrimitive, kApi_DrawPrimitiveUP,
		kApi_DrawIndexedPrimitiveUP, kApi_SetVertexDeclaration, kApi_SetFVF, kApi_SetVertexShader, kApi_SetVertexShaderConstantF,
		kApi_SetVertexShaderConstantB, kApi_SetStreamSource, kApi_SetStreamSourceFreq, kApi_SetIndices, kApi_SetPixelShader,
		kApi_SetPixelShaderConstantF, kApi_SetPixelShaderConstantB, kApi_SetRenderTarget, kApi_SetDepthStencilSurface,
		kApi_StretchRect, kApi_GetRenderTargetData, kApi_BeginScene, kApi_EndScene, kApi_Count
	};
	const char* const kApiNames[kApi_Count] = {
		"Clear", "SetTransform", "SetViewport", "SetRenderState", "SetTexture", "SetTextureStageState", "SetSamplerState",
		"SetScissorRect", "DrawPrimitive", "DrawIndexedPrimitive", "DrawPrimitiveUP", "DrawIndexedPrimitiveUP",
		"SetVertexDeclaration", "SetFVF", "SetVertexShader", "SetVertexShaderConstantF", "SetVertexShaderConstantB",
		"SetStreamSource", "SetStreamSourceFreq", "SetIndices", "SetPixelShader", "SetPixelShaderConstantF",
		"SetPixelShaderConstantB", "SetRenderTarget", "SetDepthStencilSurface", "StretchRect", "GetRenderTargetData",
		"BeginScene", "EndScene"
	};
	// the device vtable slots (d3d9.h's order)
	const int kSlots[kApi_Count] = { 43, 44, 47, 57, 65, 67, 69, 75, 81, 82, 83, 84, 87, 89, 92, 94, 98, 100, 102, 104, 107,
		109, 113, 37, 39, 34, 32, 41, 42 };

	struct ApiStats
	{
		unsigned __int64 m_calls;
		unsigned __int64 m_redundant;
		unsigned __int64 m_cycles;
		unsigned __int64 m_amount;  // constant registers, or primitives drawn
	};

	enum { kMaxSamples = 400000, kStackDepth = 10, kStackScan = 768 };
	struct Sample
	{
		DWORD m_eip;
		DWORD m_callers[kStackDepth];
	};

	int g_enabled = -1;
	char g_path[MAX_PATH];
	IDirect3DDevice9* g_device = 0;
	unsigned int g_repatched = 0;
	void* g_original[kApi_Count];
	ApiStats g_stats[kApi_Count];
	volatile LONG g_inWindow = 0;
	volatile DWORD g_renderThreadId = 0;
	HANDLE g_renderThread = 0;
	unsigned __int64 g_frames = 0;
	unsigned __int64 g_windowCycles = 0;
	unsigned __int64 g_frameStartCycles = 0;
	Sample* g_samples = 0;
	volatile LONG g_sampleCount = 0;
	unsigned __int64 g_sampleTries = 0;
	HANDLE g_sampler = 0;
	volatile LONG g_stop = 0;
	DWORD g_exeStart = 0;
	DWORD g_exeEnd = 0;

	// what the device holds, for the redundant counts (m_known 0 until a call sets it)
	struct Shadow
	{
		DWORD m_renderState[256];
		unsigned char m_renderStateKnown[256];
		void* m_texture[24];
		unsigned char m_textureKnown[24];
		DWORD m_sampler[24][16];
		unsigned char m_samplerKnown[24][16];
		DWORD m_stage[8][33];
		unsigned char m_stageKnown[8][33];
		void* m_vs;
		void* m_ps;
		void* m_decl;
		unsigned char m_vsKnown, m_psKnown, m_declKnown, m_indicesKnown;
		void* m_indices;
		void* m_stream[16];
		UINT m_streamOffset[16];
		UINT m_streamStride[16];
		unsigned char m_streamKnown[16];
		float m_vsConst[256][4];
		unsigned char m_vsConstKnown[256];
		float m_psConst[224][4];
		unsigned char m_psConstKnown[224];
	};
	Shadow g_shadow;

	// render states by state (calls, redundant) and the code that set them (return address, calls)
	unsigned __int64 g_stateCalls[256][2];
	struct Caller { DWORD m_address; unsigned __int64 m_calls; };
	Caller g_stateCallers[512];
	void CountStateCaller(DWORD address)
	{
		unsigned int h = (address * 2654435761u) >> 23;
		for (unsigned int n = 0; n < 512; ++n, h = (h + 1) & 511)
		{
			if (g_stateCallers[h].m_address == address || g_stateCallers[h].m_address == 0)
			{
				g_stateCallers[h].m_address = address;
				++g_stateCallers[h].m_calls;
				return;
			}
		}
	}

	inline int SamplerIndex(DWORD sampler)
	{
		return sampler < 16 ? static_cast<int>(sampler) : (sampler >= D3DVERTEXTEXTURESAMPLER0 && sampler <= D3DVERTEXTEXTURESAMPLER3
			? static_cast<int>(16 + sampler - D3DVERTEXTEXTURESAMPLER0) : -1);
	}

	struct Timer
	{
		Api m_api;
		unsigned __int64 m_start;
		bool m_on;
		Timer(Api api) : m_api(api), m_start(0), m_on(g_inWindow != 0)
		{
			if (m_on)
			{
				++g_stats[api].m_calls;
				m_start = __rdtsc();
			}
		}
		~Timer()
		{
			if (m_on)
			{
				g_stats[m_api].m_cycles += __rdtsc() - m_start;
			}
		}
		void Redundant(bool redundant, unsigned __int64 amount = 0)
		{
			if (m_on)
			{
				g_stats[m_api].m_redundant += redundant ? 1 : 0;
				g_stats[m_api].m_amount += amount;
			}
		}
	};

#define SL_PROBE_ORIGINAL(api, type) reinterpret_cast<type>(g_original[api])

	typedef HRESULT (__stdcall* Clear_t)(IDirect3DDevice9*, DWORD, const D3DRECT*, DWORD, D3DCOLOR, float, DWORD);
	HRESULT __stdcall Hook_Clear(IDirect3DDevice9* d, DWORD n, const D3DRECT* r, DWORD f, D3DCOLOR c, float z, DWORD s)
	{
		Timer t(kApi_Clear);
		return SL_PROBE_ORIGINAL(kApi_Clear, Clear_t)(d, n, r, f, c, z, s);
	}
	typedef HRESULT (__stdcall* SetTransform_t)(IDirect3DDevice9*, D3DTRANSFORMSTATETYPE, const D3DMATRIX*);
	HRESULT __stdcall Hook_SetTransform(IDirect3DDevice9* d, D3DTRANSFORMSTATETYPE s, const D3DMATRIX* m)
	{
		Timer t(kApi_SetTransform);
		return SL_PROBE_ORIGINAL(kApi_SetTransform, SetTransform_t)(d, s, m);
	}
	typedef HRESULT (__stdcall* SetViewport_t)(IDirect3DDevice9*, const D3DVIEWPORT9*);
	HRESULT __stdcall Hook_SetViewport(IDirect3DDevice9* d, const D3DVIEWPORT9* v)
	{
		Timer t(kApi_SetViewport);
		return SL_PROBE_ORIGINAL(kApi_SetViewport, SetViewport_t)(d, v);
	}
	typedef HRESULT (__stdcall* SetRenderState_t)(IDirect3DDevice9*, D3DRENDERSTATETYPE, DWORD);
	HRESULT __stdcall Hook_SetRenderState(IDirect3DDevice9* d, D3DRENDERSTATETYPE s, DWORD v)
	{
		Timer t(kApi_SetRenderState);
		if (static_cast<unsigned int>(s) < 256)
		{
			const bool redundant = g_shadow.m_renderStateKnown[s] != 0 && g_shadow.m_renderState[s] == v;
			t.Redundant(redundant);
			if (g_inWindow != 0)
			{
				++g_stateCalls[s][0];
				g_stateCalls[s][1] += redundant ? 1 : 0;
				CountStateCaller(reinterpret_cast<DWORD>(_ReturnAddress()));
			}
			g_shadow.m_renderState[s] = v;
			g_shadow.m_renderStateKnown[s] = 1;
		}
		return SL_PROBE_ORIGINAL(kApi_SetRenderState, SetRenderState_t)(d, s, v);
	}
	typedef HRESULT (__stdcall* SetTexture_t)(IDirect3DDevice9*, DWORD, IDirect3DBaseTexture9*);
	HRESULT __stdcall Hook_SetTexture(IDirect3DDevice9* d, DWORD sampler, IDirect3DBaseTexture9* texture)
	{
		Timer t(kApi_SetTexture);
		const int i = SamplerIndex(sampler);
		if (i >= 0)
		{
			t.Redundant(g_shadow.m_textureKnown[i] != 0 && g_shadow.m_texture[i] == texture);
			g_shadow.m_texture[i] = texture;
			g_shadow.m_textureKnown[i] = 1;
		}
		return SL_PROBE_ORIGINAL(kApi_SetTexture, SetTexture_t)(d, sampler, texture);
	}
	typedef HRESULT (__stdcall* SetTextureStageState_t)(IDirect3DDevice9*, DWORD, D3DTEXTURESTAGESTATETYPE, DWORD);
	HRESULT __stdcall Hook_SetTextureStageState(IDirect3DDevice9* d, DWORD stage, D3DTEXTURESTAGESTATETYPE s, DWORD v)
	{
		Timer t(kApi_SetTextureStageState);
		if (stage < 8 && static_cast<unsigned int>(s) < 33)
		{
			t.Redundant(g_shadow.m_stageKnown[stage][s] != 0 && g_shadow.m_stage[stage][s] == v);
			g_shadow.m_stage[stage][s] = v;
			g_shadow.m_stageKnown[stage][s] = 1;
		}
		return SL_PROBE_ORIGINAL(kApi_SetTextureStageState, SetTextureStageState_t)(d, stage, s, v);
	}
	typedef HRESULT (__stdcall* SetSamplerState_t)(IDirect3DDevice9*, DWORD, D3DSAMPLERSTATETYPE, DWORD);
	HRESULT __stdcall Hook_SetSamplerState(IDirect3DDevice9* d, DWORD sampler, D3DSAMPLERSTATETYPE s, DWORD v)
	{
		Timer t(kApi_SetSamplerState);
		const int i = SamplerIndex(sampler);
		if (i >= 0 && static_cast<unsigned int>(s) < 16)
		{
			t.Redundant(g_shadow.m_samplerKnown[i][s] != 0 && g_shadow.m_sampler[i][s] == v);
			g_shadow.m_sampler[i][s] = v;
			g_shadow.m_samplerKnown[i][s] = 1;
		}
		return SL_PROBE_ORIGINAL(kApi_SetSamplerState, SetSamplerState_t)(d, sampler, s, v);
	}
	typedef HRESULT (__stdcall* SetScissorRect_t)(IDirect3DDevice9*, const RECT*);
	HRESULT __stdcall Hook_SetScissorRect(IDirect3DDevice9* d, const RECT* r)
	{
		Timer t(kApi_SetScissorRect);
		return SL_PROBE_ORIGINAL(kApi_SetScissorRect, SetScissorRect_t)(d, r);
	}
	typedef HRESULT (__stdcall* DrawPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT);
	HRESULT __stdcall Hook_DrawPrimitive(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, UINT start, UINT count)
	{
		Timer t(kApi_DrawPrimitive);
		t.Redundant(false, count);
		return SL_PROBE_ORIGINAL(kApi_DrawPrimitive, DrawPrimitive_t)(d, type, start, count);
	}
	typedef HRESULT (__stdcall* DrawIndexedPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
	HRESULT __stdcall Hook_DrawIndexedPrimitive(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, INT base, UINT minVertex, UINT vertices,
		UINT start, UINT count)
	{
		Timer t(kApi_DrawIndexedPrimitive);
		t.Redundant(false, count);
		return SL_PROBE_ORIGINAL(kApi_DrawIndexedPrimitive, DrawIndexedPrimitive_t)(d, type, base, minVertex, vertices, start, count);
	}
	typedef HRESULT (__stdcall* DrawPrimitiveUP_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, const void*, UINT);
	HRESULT __stdcall Hook_DrawPrimitiveUP(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, UINT count, const void* data, UINT stride)
	{
		Timer t(kApi_DrawPrimitiveUP);
		t.Redundant(false, count);
		// the UP draws leave stream 0 and the indices unset
		g_shadow.m_streamKnown[0] = 0;
		return SL_PROBE_ORIGINAL(kApi_DrawPrimitiveUP, DrawPrimitiveUP_t)(d, type, count, data, stride);
	}
	typedef HRESULT (__stdcall* DrawIndexedPrimitiveUP_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT, UINT, const void*, D3DFORMAT,
		const void*, UINT);
	HRESULT __stdcall Hook_DrawIndexedPrimitiveUP(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, UINT minVertex, UINT vertices, UINT count,
		const void* indices, D3DFORMAT format, const void* data, UINT stride)
	{
		Timer t(kApi_DrawIndexedPrimitiveUP);
		t.Redundant(false, count);
		g_shadow.m_streamKnown[0] = 0;
		g_shadow.m_indicesKnown = 0;
		return SL_PROBE_ORIGINAL(kApi_DrawIndexedPrimitiveUP, DrawIndexedPrimitiveUP_t)(d, type, minVertex, vertices, count, indices, format,
			data, stride);
	}
	typedef HRESULT (__stdcall* SetVertexDeclaration_t)(IDirect3DDevice9*, IDirect3DVertexDeclaration9*);
	HRESULT __stdcall Hook_SetVertexDeclaration(IDirect3DDevice9* d, IDirect3DVertexDeclaration9* decl)
	{
		Timer t(kApi_SetVertexDeclaration);
		t.Redundant(g_shadow.m_declKnown != 0 && g_shadow.m_decl == decl);
		g_shadow.m_decl = decl;
		g_shadow.m_declKnown = 1;
		return SL_PROBE_ORIGINAL(kApi_SetVertexDeclaration, SetVertexDeclaration_t)(d, decl);
	}
	typedef HRESULT (__stdcall* SetFVF_t)(IDirect3DDevice9*, DWORD);
	HRESULT __stdcall Hook_SetFVF(IDirect3DDevice9* d, DWORD fvf)
	{
		Timer t(kApi_SetFVF);
		g_shadow.m_declKnown = 0;
		return SL_PROBE_ORIGINAL(kApi_SetFVF, SetFVF_t)(d, fvf);
	}
	typedef HRESULT (__stdcall* SetVertexShader_t)(IDirect3DDevice9*, IDirect3DVertexShader9*);
	HRESULT __stdcall Hook_SetVertexShader(IDirect3DDevice9* d, IDirect3DVertexShader9* shader)
	{
		Timer t(kApi_SetVertexShader);
		t.Redundant(g_shadow.m_vsKnown != 0 && g_shadow.m_vs == shader);
		g_shadow.m_vs = shader;
		g_shadow.m_vsKnown = 1;
		return SL_PROBE_ORIGINAL(kApi_SetVertexShader, SetVertexShader_t)(d, shader);
	}
	// redundant when every register sent already holds the value
	bool SameConstants(float (*shadow)[4], unsigned char* known, UINT limit, UINT start, const float* data, UINT count)
	{
		bool same = true;
		for (UINT i = 0; i < count; ++i)
		{
			const UINT r = start + i;
			if (r >= limit)
			{
				same = false;
				continue;
			}
			if (known[r] == 0 || memcmp(shadow[r], data + i * 4, 16) != 0)
			{
				same = false;
				memcpy(shadow[r], data + i * 4, 16);
				known[r] = 1;
			}
		}
		return same;
	}
	typedef HRESULT (__stdcall* SetConstantF_t)(IDirect3DDevice9*, UINT, const float*, UINT);
	HRESULT __stdcall Hook_SetVertexShaderConstantF(IDirect3DDevice9* d, UINT start, const float* data, UINT count)
	{
		Timer t(kApi_SetVertexShaderConstantF);
		t.Redundant(SameConstants(g_shadow.m_vsConst, g_shadow.m_vsConstKnown, 256, start, data, count), count);
		return SL_PROBE_ORIGINAL(kApi_SetVertexShaderConstantF, SetConstantF_t)(d, start, data, count);
	}
	typedef HRESULT (__stdcall* SetConstantB_t)(IDirect3DDevice9*, UINT, const BOOL*, UINT);
	HRESULT __stdcall Hook_SetVertexShaderConstantB(IDirect3DDevice9* d, UINT start, const BOOL* data, UINT count)
	{
		Timer t(kApi_SetVertexShaderConstantB);
		t.Redundant(false, count);
		return SL_PROBE_ORIGINAL(kApi_SetVertexShaderConstantB, SetConstantB_t)(d, start, data, count);
	}
	typedef HRESULT (__stdcall* SetStreamSource_t)(IDirect3DDevice9*, UINT, IDirect3DVertexBuffer9*, UINT, UINT);
	HRESULT __stdcall Hook_SetStreamSource(IDirect3DDevice9* d, UINT stream, IDirect3DVertexBuffer9* buffer, UINT offset, UINT stride)
	{
		Timer t(kApi_SetStreamSource);
		if (stream < 16)
		{
			t.Redundant(g_shadow.m_streamKnown[stream] != 0 && g_shadow.m_stream[stream] == buffer && g_shadow.m_streamOffset[stream] == offset &&
				g_shadow.m_streamStride[stream] == stride);
			g_shadow.m_stream[stream] = buffer;
			g_shadow.m_streamOffset[stream] = offset;
			g_shadow.m_streamStride[stream] = stride;
			g_shadow.m_streamKnown[stream] = 1;
		}
		return SL_PROBE_ORIGINAL(kApi_SetStreamSource, SetStreamSource_t)(d, stream, buffer, offset, stride);
	}
	typedef HRESULT (__stdcall* SetStreamSourceFreq_t)(IDirect3DDevice9*, UINT, UINT);
	HRESULT __stdcall Hook_SetStreamSourceFreq(IDirect3DDevice9* d, UINT stream, UINT divider)
	{
		Timer t(kApi_SetStreamSourceFreq);
		return SL_PROBE_ORIGINAL(kApi_SetStreamSourceFreq, SetStreamSourceFreq_t)(d, stream, divider);
	}
	typedef HRESULT (__stdcall* SetIndices_t)(IDirect3DDevice9*, IDirect3DIndexBuffer9*);
	HRESULT __stdcall Hook_SetIndices(IDirect3DDevice9* d, IDirect3DIndexBuffer9* indices)
	{
		Timer t(kApi_SetIndices);
		t.Redundant(g_shadow.m_indicesKnown != 0 && g_shadow.m_indices == indices);
		g_shadow.m_indices = indices;
		g_shadow.m_indicesKnown = 1;
		return SL_PROBE_ORIGINAL(kApi_SetIndices, SetIndices_t)(d, indices);
	}
	typedef HRESULT (__stdcall* SetPixelShader_t)(IDirect3DDevice9*, IDirect3DPixelShader9*);
	HRESULT __stdcall Hook_SetPixelShader(IDirect3DDevice9* d, IDirect3DPixelShader9* shader)
	{
		Timer t(kApi_SetPixelShader);
		t.Redundant(g_shadow.m_psKnown != 0 && g_shadow.m_ps == shader);
		g_shadow.m_ps = shader;
		g_shadow.m_psKnown = 1;
		return SL_PROBE_ORIGINAL(kApi_SetPixelShader, SetPixelShader_t)(d, shader);
	}
	HRESULT __stdcall Hook_SetPixelShaderConstantF(IDirect3DDevice9* d, UINT start, const float* data, UINT count)
	{
		Timer t(kApi_SetPixelShaderConstantF);
		t.Redundant(SameConstants(g_shadow.m_psConst, g_shadow.m_psConstKnown, 224, start, data, count), count);
		return SL_PROBE_ORIGINAL(kApi_SetPixelShaderConstantF, SetConstantF_t)(d, start, data, count);
	}
	HRESULT __stdcall Hook_SetPixelShaderConstantB(IDirect3DDevice9* d, UINT start, const BOOL* data, UINT count)
	{
		Timer t(kApi_SetPixelShaderConstantB);
		t.Redundant(false, count);
		return SL_PROBE_ORIGINAL(kApi_SetPixelShaderConstantB, SetConstantB_t)(d, start, data, count);
	}
	typedef HRESULT (__stdcall* SetRenderTarget_t)(IDirect3DDevice9*, DWORD, IDirect3DSurface9*);
	HRESULT __stdcall Hook_SetRenderTarget(IDirect3DDevice9* d, DWORD index, IDirect3DSurface9* surface)
	{
		Timer t(kApi_SetRenderTarget);
		return SL_PROBE_ORIGINAL(kApi_SetRenderTarget, SetRenderTarget_t)(d, index, surface);
	}
	typedef HRESULT (__stdcall* SetDepthStencilSurface_t)(IDirect3DDevice9*, IDirect3DSurface9*);
	HRESULT __stdcall Hook_SetDepthStencilSurface(IDirect3DDevice9* d, IDirect3DSurface9* surface)
	{
		Timer t(kApi_SetDepthStencilSurface);
		return SL_PROBE_ORIGINAL(kApi_SetDepthStencilSurface, SetDepthStencilSurface_t)(d, surface);
	}
	typedef HRESULT (__stdcall* StretchRect_t)(IDirect3DDevice9*, IDirect3DSurface9*, const RECT*, IDirect3DSurface9*, const RECT*,
		D3DTEXTUREFILTERTYPE);
	HRESULT __stdcall Hook_StretchRect(IDirect3DDevice9* d, IDirect3DSurface9* a, const RECT* ar, IDirect3DSurface9* b, const RECT* br,
		D3DTEXTUREFILTERTYPE filter)
	{
		Timer t(kApi_StretchRect);
		return SL_PROBE_ORIGINAL(kApi_StretchRect, StretchRect_t)(d, a, ar, b, br, filter);
	}
	typedef HRESULT (__stdcall* GetRenderTargetData_t)(IDirect3DDevice9*, IDirect3DSurface9*, IDirect3DSurface9*);
	HRESULT __stdcall Hook_GetRenderTargetData(IDirect3DDevice9* d, IDirect3DSurface9* a, IDirect3DSurface9* b)
	{
		Timer t(kApi_GetRenderTargetData);
		return SL_PROBE_ORIGINAL(kApi_GetRenderTargetData, GetRenderTargetData_t)(d, a, b);
	}
	typedef HRESULT (__stdcall* Scene_t)(IDirect3DDevice9*);
	HRESULT __stdcall Hook_BeginScene(IDirect3DDevice9* d)
	{
		Timer t(kApi_BeginScene);
		return SL_PROBE_ORIGINAL(kApi_BeginScene, Scene_t)(d);
	}
	HRESULT __stdcall Hook_EndScene(IDirect3DDevice9* d)
	{
		Timer t(kApi_EndScene);
		return SL_PROBE_ORIGINAL(kApi_EndScene, Scene_t)(d);
	}

	void* const kHooks[kApi_Count] = {
		&Hook_Clear, &Hook_SetTransform, &Hook_SetViewport, &Hook_SetRenderState, &Hook_SetTexture, &Hook_SetTextureStageState,
		&Hook_SetSamplerState, &Hook_SetScissorRect, &Hook_DrawPrimitive, &Hook_DrawIndexedPrimitive, &Hook_DrawPrimitiveUP,
		&Hook_DrawIndexedPrimitiveUP, &Hook_SetVertexDeclaration, &Hook_SetFVF, &Hook_SetVertexShader, &Hook_SetVertexShaderConstantF,
		&Hook_SetVertexShaderConstantB, &Hook_SetStreamSource, &Hook_SetStreamSourceFreq, &Hook_SetIndices, &Hook_SetPixelShader,
		&Hook_SetPixelShaderConstantF, &Hook_SetPixelShaderConstantB, &Hook_SetRenderTarget, &Hook_SetDepthStencilSurface,
		&Hook_StretchRect, &Hook_GetRenderTargetData, &Hook_BeginScene, &Hook_EndScene
	};

	// a return address into the game's code: the bytes before it are a call
	bool IsReturnAddress(DWORD value)
	{
		if (value < g_exeStart + 6 || value >= g_exeEnd)
		{
			return false;
		}
		const unsigned char* const p = reinterpret_cast<const unsigned char*>(value);
		if (p[-5] == 0xE8)
		{
			return true;  // call rel32
		}
		if (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10)
		{
			return true;  // call [reg] or call reg
		}
		if (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10)
		{
			return true;  // call [reg+disp8]
		}
		if (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10)
		{
			return true;  // call [reg+disp32] or call [abs]
		}
		if (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10)
		{
			return true;  // call [reg*scale+disp32]
		}
		return false;
	}

	DWORD WINAPI SamplerThread(void*)
	{
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
		static DWORD s_stack[kStackScan];
		while (g_stop == 0)
		{
			Sleep(0);
			// about 2 kHz: half a millisecond between samples
			const DWORD start = GetTickCount();
			LARGE_INTEGER frequency, now, until;
			QueryPerformanceFrequency(&frequency);
			QueryPerformanceCounter(&now);
			until.QuadPart = now.QuadPart + frequency.QuadPart / 2000;
			while (now.QuadPart < until.QuadPart && g_stop == 0)
			{
				YieldProcessor();
				QueryPerformanceCounter(&now);
				if (GetTickCount() - start > 2)
				{
					Sleep(0);
				}
			}
			if (g_inWindow == 0 || g_renderThread == 0 || g_sampleCount >= kMaxSamples)
			{
				Sleep(1);
				continue;
			}
			++g_sampleTries;
			if (SuspendThread(g_renderThread) == static_cast<DWORD>(-1))
			{
				continue;
			}
			CONTEXT context;
			context.ContextFlags = CONTEXT_CONTROL;
			unsigned int words = 0;
			const bool got = GetThreadContext(g_renderThread, &context) != 0;
			if (got)
			{
				// the stack above esp is the thread's own and committed: read without touching the heap
				MEMORY_BASIC_INFORMATION info;
				if (VirtualQuery(reinterpret_cast<void*>(context.Esp), &info, sizeof(info)) != 0)
				{
					const DWORD end = reinterpret_cast<DWORD>(info.BaseAddress) + info.RegionSize;
					words = (end - context.Esp) / 4;
					if (words > kStackScan)
					{
						words = kStackScan;
					}
					memcpy(s_stack, reinterpret_cast<void*>(context.Esp), words * 4);
				}
			}
			ResumeThread(g_renderThread);
			if (!got)
			{
				continue;
			}
			Sample& sample = g_samples[g_sampleCount];
			sample.m_eip = context.Eip;
			unsigned int found = 0;
			for (unsigned int i = 0; i < words && found < kStackDepth; ++i)
			{
				if (IsReturnAddress(s_stack[i]))
				{
					sample.m_callers[found++] = s_stack[i];
				}
			}
			for (; found < kStackDepth; ++found)
			{
				sample.m_callers[found] = 0;
			}
			InterlockedIncrement(&g_sampleCount);
		}
		return 0;
	}

	// the hooks into the device's vtable; the runtime rewrites some slots after the device is made (its fast paths),
	// so they are checked again every frame and what replaced a hook becomes the function it calls
	bool Patch()
	{
		void** const vtable = *reinterpret_cast<void***>(g_device);
		bool changed = false;
		for (int i = 0; i < kApi_Count; ++i)
		{
			changed = changed || vtable[kSlots[i]] != kHooks[i];
		}
		if (!changed)
		{
			return true;
		}
		DWORD old;
		if (VirtualProtect(vtable, 119 * sizeof(void*), PAGE_EXECUTE_READWRITE, &old) == 0)
		{
			return false;
		}
		for (int i = 0; i < kApi_Count; ++i)
		{
			if (vtable[kSlots[i]] != kHooks[i])
			{
				g_original[i] = vtable[kSlots[i]];
				vtable[kSlots[i]] = kHooks[i];
				++g_repatched;
			}
		}
		VirtualProtect(vtable, 119 * sizeof(void*), old, &old);
		FlushInstructionCache(GetCurrentProcess(), vtable, 119 * sizeof(void*));
		return true;
	}

	bool Enabled()
	{
		if (g_enabled < 0)
		{
			const DWORD length = GetEnvironmentVariableA("SART_RENDER_PROBE", g_path, sizeof(g_path));
			g_enabled = length != 0 && length < sizeof(g_path) ? 1 : 0;
		}
		return g_enabled > 0;
	}
}

void SlRenderProbe_Attach(IDirect3DDevice9* device)
{
	if (!Enabled() || device == 0 || g_device != 0)
	{
		return;
	}
	g_device = device;
	if (!Patch())
	{
		g_enabled = 0;
		return;
	}
	// the game's code: the exe's image
	const HMODULE exe = GetModuleHandleA(0);
	const IMAGE_DOS_HEADER* const dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(exe);
	const IMAGE_NT_HEADERS* const nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(reinterpret_cast<const char*>(exe) + dos->e_lfanew);
	g_exeStart = reinterpret_cast<DWORD>(exe) + nt->OptionalHeader.BaseOfCode;
	g_exeEnd = g_exeStart + nt->OptionalHeader.SizeOfCode;
	g_samples = static_cast<Sample*>(VirtualAlloc(0, sizeof(Sample) * kMaxSamples, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (g_samples != 0)
	{
		g_sampler = CreateThread(0, 0, &SamplerThread, 0, 0, 0);
	}
}

void SlRenderProbe_FrameStart(unsigned int inWindow)
{
	if (g_enabled <= 0)
	{
		return;
	}
	if (g_renderThreadId == 0)
	{
		g_renderThreadId = GetCurrentThreadId();
		g_renderThread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, g_renderThreadId);
	}
	Patch();
	g_inWindow = inWindow != 0 ? 1 : 0;
	g_frameStartCycles = __rdtsc();
}

void SlRenderProbe_FrameEnd()
{
	if (g_enabled <= 0 || g_inWindow == 0)
	{
		return;
	}
	++g_frames;
	g_windowCycles += __rdtsc() - g_frameStartCycles;
}

void SlRenderProbe_DeviceReset()
{
	if (g_enabled > 0)
	{
		memset(&g_shadow, 0, sizeof(g_shadow));
	}
}

void SlRenderProbe_Close()
{
	if (g_enabled <= 0)
	{
		return;
	}
	g_inWindow = 0;
	g_stop = 1;
	if (g_sampler != 0)
	{
		WaitForSingleObject(g_sampler, 2000);
	}
	g_enabled = 0;
	FILE* const file = fopen(g_path, "w");
	if (file == 0)
	{
		return;
	}
	// cycles a millisecond, from the counter over a short wait
	LARGE_INTEGER frequency, a, b;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&a);
	const unsigned __int64 t0 = __rdtsc();
	Sleep(50);
	QueryPerformanceCounter(&b);
	const unsigned __int64 t1 = __rdtsc();
	const double cyclesPerMs = static_cast<double>(t1 - t0) / (static_cast<double>(b.QuadPart - a.QuadPart) * 1000.0 /
		static_cast<double>(frequency.QuadPart));
	const double frames = g_frames != 0 ? static_cast<double>(g_frames) : 1.0;
	fprintf(file, "# frames %I64u\n# frameMs %.3f\n# samples %ld of %I64u\n# repatched %u\n", g_frames, g_windowCycles / cyclesPerMs / frames,
		g_sampleCount, g_sampleTries, g_repatched);
	fprintf(file, "# api calls/frame redundant/frame us/frame amount/frame\n");
	for (int i = 0; i < kApi_Count; ++i)
	{
		const ApiStats& s = g_stats[i];
		if (s.m_calls != 0)
		{
			fprintf(file, "A %s %.1f %.1f %.1f %.1f\n", kApiNames[i], s.m_calls / frames, s.m_redundant / frames,
				s.m_cycles / cyclesPerMs * 1000.0 / frames, s.m_amount / frames);
		}
	}
	// modules, for the samples outside the game
	const DWORD exeBase = reinterpret_cast<DWORD>(GetModuleHandleA(0));
	for (int s = 0; s < 256; ++s)
	{
		if (g_stateCalls[s][0] != 0)
		{
			fprintf(file, "R %d %.1f %.1f\n", s, g_stateCalls[s][0] / frames, g_stateCalls[s][1] / frames);
		}
	}
	for (int i = 0; i < 512; ++i)
	{
		if (g_stateCallers[i].m_address != 0)
		{
			fprintf(file, "C %08lx %.1f\n", g_stateCallers[i].m_address, g_stateCallers[i].m_calls / frames);
		}
	}
	fprintf(file, "# exe %08lx\n", exeBase);
	HMODULE last = 0;
	for (LONG i = 0; i < g_sampleCount; ++i)
	{
		const Sample& sample = g_samples[i];
		HMODULE module = 0;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<const char*>(sample.m_eip), &module);
		char name[MAX_PATH] = "?";
		if (module != 0 && module != last)
		{
			GetModuleFileNameA(module, name, sizeof(name));
			const char* const slash = strrchr(name, '\\');
			fprintf(file, "M %08lx %s\n", reinterpret_cast<DWORD>(module), slash != 0 ? slash + 1 : name);			last = module;
		}
		fprintf(file, "S %08lx %08lx", reinterpret_cast<DWORD>(module), sample.m_eip);
		for (int k = 0; k < kStackDepth && sample.m_callers[k] != 0; ++k)
		{
			fprintf(file, " %08lx", sample.m_callers[k]);
		}
		fprintf(file, "\n");
	}
	fclose(file);
}

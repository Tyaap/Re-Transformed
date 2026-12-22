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
		DWORD_PTR m_eip;
		DWORD_PTR m_callers[kStackDepth];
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
	DWORD_PTR g_exeStart = 0;
	DWORD_PTR g_exeEnd = 0;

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

	// GPU time by pass: timestamp queries where render target 0 changes, around copies and read backs, and at the
	// frame's start and end (after its present). A segment is the GPU time from one timestamp to the next
	enum { kGpuFrames = 8, kGpuStamps = 192, kGpuCallers = 3, kGpuKeys = 1024 };
	enum GpuKind { kGpu_Start, kGpu_Target, kGpu_StretchRect, kGpu_ReadBack, kGpu_Resume };
	struct GpuSegment
	{
		DWORD_PTR m_callers[kGpuCallers];  // game return addresses on the stack, nearest first
		UINT m_width;
		UINT m_height;
		DWORD m_target;  // the target's format (the destination's for a copy, the source's for a read back)
		DWORD m_depth;  // the depth buffer's format (0: none)
		unsigned int m_kind;
		unsigned int m_draws;
		unsigned int m_prims;
		unsigned int m_clears;
	};
	struct GpuFrame
	{
		IDirect3DQuery9* m_disjoint;
		IDirect3DQuery9* m_frequency;
		IDirect3DQuery9* m_stamps[kGpuStamps];
		GpuSegment m_segments[kGpuStamps];
		unsigned int m_count;  // timestamps issued; segment k is from timestamp k to k + 1
		bool m_pending;
		bool m_overflow;
	};
	// a segment by what it is and how many alike came before it in the frame, summed over the frames timed
	struct GpuKey
	{
		GpuSegment m_segment;
		unsigned int m_ordinal;
		double m_ms;
		double m_draws;
		double m_prims;
		double m_clears;
		double m_index;
		unsigned __int64 m_seen;
	};
	GpuFrame g_gpu[kGpuFrames];
	int g_gpuState = 0;  // 0 queries not made, 1 made, -1 not supported
	GpuFrame* g_gpuOpen = 0;
	unsigned int g_gpuNext = 0;
	GpuKey g_gpuKeys[kGpuKeys];
	unsigned int g_gpuKeyCount = 0;
	unsigned __int64 g_gpuFrames = 0;
	unsigned __int64 g_gpuSkipped = 0;
	unsigned __int64 g_gpuDropped = 0;
	double g_gpuTotalMs = 0.0;
	IDirect3DSurface9* g_gpuTarget = 0;  // not referenced: compared only
	UINT g_gpuTargetWidth = 0;
	UINT g_gpuTargetHeight = 0;
	DWORD g_gpuTargetFormat = 0;
	DWORD g_gpuDepthFormat = 0;

	// buffer locks in the window: discard, no overwrite, other; and the discards by buffer size
	enum { kLock_Discard, kLock_NoOverwrite, kLock_Other, kLock_Count, kLockSizes = 64 };
	volatile LONG64 g_locks[kLock_Count];
	volatile LONG64 g_lockBuffer[kLock_Count];  // the buffers' whole sizes
	volatile LONG64 g_lockBytes[kLock_Count];  // what the locks asked for
	struct LockSize { volatile LONG m_bytes; volatile LONG64 m_count; };
	LockSize g_discardSizes[kLockSizes];

	bool IsReturnAddress(DWORD_PTR value);

	void GpuRelease()
	{
		for (int i = 0; i < kGpuFrames; ++i)
		{
			GpuFrame& f = g_gpu[i];
			IDirect3DQuery9** const all[2] = { &f.m_disjoint, &f.m_frequency };
			for (int k = 0; k < 2; ++k)
			{
				if (*all[k] != 0)
				{
					(*all[k])->Release();
					*all[k] = 0;
				}
			}
			for (int k = 0; k < kGpuStamps; ++k)
			{
				if (f.m_stamps[k] != 0)
				{
					f.m_stamps[k]->Release();
					f.m_stamps[k] = 0;
				}
			}
			f.m_pending = false;
			f.m_count = 0;
		}
		g_gpuOpen = 0;
	}

	bool GpuCreate()
	{
		for (int i = 0; i < kGpuFrames; ++i)
		{
			GpuFrame& f = g_gpu[i];
			if (g_device->CreateQuery(D3DQUERYTYPE_TIMESTAMPDISJOINT, &f.m_disjoint) != S_OK ||
				g_device->CreateQuery(D3DQUERYTYPE_TIMESTAMPFREQ, &f.m_frequency) != S_OK)
			{
				return false;
			}
			for (int k = 0; k < kGpuStamps; ++k)
			{
				if (g_device->CreateQuery(D3DQUERYTYPE_TIMESTAMP, &f.m_stamps[k]) != S_OK)
				{
					return false;
				}
			}
		}
		return true;
	}

	void GpuDescribe(IDirect3DSurface9* surface, UINT& width, UINT& height, DWORD& format)
	{
		D3DSURFACE_DESC desc;
		if (surface != 0 && surface->GetDesc(&desc) == S_OK)
		{
			width = desc.Width;
			height = desc.Height;
			format = static_cast<DWORD>(desc.Format);
		}
		else
		{
			width = height = 0;
			format = 0;
		}
	}

	// a timestamp: the open segment ends and one of this kind starts (surface: what it writes or reads, else the
	// target). stack: the hook's return address, where the game's callers are looked for
	void GpuStamp(unsigned int kind, void* stack, IDirect3DSurface9* surface)
	{
		GpuFrame* const frame = g_gpuOpen;
		if (frame == 0 || GetCurrentThreadId() != g_renderThreadId)
		{
			return;
		}
		// the last timestamp is the frame's end
		if (frame->m_count + 1 >= kGpuStamps)
		{
			frame->m_overflow = true;
			return;
		}
		frame->m_stamps[frame->m_count]->Issue(D3DISSUE_END);
		GpuSegment& s = frame->m_segments[frame->m_count++];
		s.m_kind = kind;
		s.m_draws = s.m_prims = s.m_clears = 0;
		s.m_depth = g_gpuDepthFormat;
		if (surface != 0)
		{
			GpuDescribe(surface, s.m_width, s.m_height, s.m_target);
		}
		else
		{
			s.m_width = g_gpuTargetWidth;
			s.m_height = g_gpuTargetHeight;
			s.m_target = g_gpuTargetFormat;
		}
		unsigned int found = 0;
		const DWORD_PTR* const p = static_cast<const DWORD_PTR*>(stack);
		MEMORY_BASIC_INFORMATION info;
		if (p != 0 && VirtualQuery(p, &info, sizeof(info)) != 0)
		{
			const DWORD_PTR* const end = reinterpret_cast<const DWORD_PTR*>(static_cast<const char*>(info.BaseAddress) + info.RegionSize);
			for (unsigned int i = 0; p + i < end && i < kStackScan && found < kGpuCallers; ++i)
			{
				if (IsReturnAddress(p[i]) && (found == 0 || s.m_callers[found - 1] != p[i]))
				{
					s.m_callers[found++] = p[i];
				}
			}
		}
		for (; found < kGpuCallers; ++found)
		{
			s.m_callers[found] = 0;
		}
	}

	inline GpuSegment* GpuSegmentOpen()
	{
		GpuFrame* const frame = g_gpuOpen;
		return frame != 0 && frame->m_count != 0 && GetCurrentThreadId() == g_renderThreadId
			? &frame->m_segments[frame->m_count - 1] : 0;
	}

	inline void GpuDraw(UINT prims)
	{
		if (GpuSegment* const s = GpuSegmentOpen())
		{
			++s->m_draws;
			s->m_prims += prims;
		}
	}

	bool GpuSame(const GpuSegment& a, const GpuSegment& b)
	{
		return a.m_kind == b.m_kind && a.m_width == b.m_width && a.m_height == b.m_height && a.m_target == b.m_target &&
			a.m_depth == b.m_depth && memcmp(a.m_callers, b.m_callers, sizeof(a.m_callers)) == 0;
	}

	void GpuAdd(const GpuFrame& f, const UINT64* stamps, UINT64 frequency)
	{
		const double toMs = 1000.0 / static_cast<double>(frequency);
		for (unsigned int k = 0; k + 1 < f.m_count; ++k)
		{
			const GpuSegment& s = f.m_segments[k];
			unsigned int ordinal = 0;
			for (unsigned int j = 0; j < k; ++j)
			{
				ordinal += GpuSame(f.m_segments[j], s) ? 1 : 0;
			}
			GpuKey* key = 0;
			for (unsigned int j = 0; j < g_gpuKeyCount && key == 0; ++j)
			{
				if (g_gpuKeys[j].m_ordinal == ordinal && GpuSame(g_gpuKeys[j].m_segment, s))
				{
					key = &g_gpuKeys[j];
				}
			}
			if (key == 0)
			{
				if (g_gpuKeyCount == kGpuKeys)
				{
					continue;
				}
				key = &g_gpuKeys[g_gpuKeyCount++];
				memset(key, 0, sizeof(*key));
				key->m_segment = s;
				key->m_ordinal = ordinal;
			}
			key->m_ms += static_cast<double>(static_cast<__int64>(stamps[k + 1] - stamps[k])) * toMs;
			key->m_draws += s.m_draws;
			key->m_prims += s.m_prims;
			key->m_clears += s.m_clears;
			key->m_index += k;
			++key->m_seen;
		}
		g_gpuTotalMs += static_cast<double>(static_cast<__int64>(stamps[f.m_count - 1] - stamps[0])) * toMs;
		++g_gpuFrames;
	}

	// the frames whose timestamps have all come back
	void GpuCollect()
	{
		for (int i = 0; i < kGpuFrames; ++i)
		{
			GpuFrame& f = g_gpu[i];
			if (!f.m_pending)
			{
				continue;
			}
			UINT64 stamps[kGpuStamps];
			BOOL disjoint = TRUE;
			UINT64 frequency = 0;
			if (f.m_stamps[f.m_count - 1]->GetData(&stamps[f.m_count - 1], sizeof(UINT64), 0) != S_OK ||
				f.m_disjoint->GetData(&disjoint, sizeof(disjoint), 0) != S_OK ||
				f.m_frequency->GetData(&frequency, sizeof(frequency), 0) != S_OK)
			{
				continue;
			}
			f.m_pending = false;
			bool ok = disjoint == FALSE && frequency != 0 && !f.m_overflow;
			for (unsigned int k = 0; ok && k + 1 < f.m_count; ++k)
			{
				ok = f.m_stamps[k]->GetData(&stamps[k], sizeof(UINT64), 0) == S_OK;
			}
			if (ok)
			{
				GpuAdd(f, stamps, frequency);
			}
			else
			{
				++g_gpuDropped;
			}
		}
	}

	void GpuBegin()
	{
		if (g_gpuState == 0)
		{
			g_gpuState = GpuCreate() ? 1 : -1;
			if (g_gpuState < 0)
			{
				GpuRelease();
			}
		}
		if (g_gpuState <= 0)
		{
			return;
		}
		GpuFrame& f = g_gpu[g_gpuNext];
		if (f.m_pending)
		{
			++g_gpuSkipped;  // not back yet: this frame goes untimed rather than wait
			return;
		}
		g_gpuNext = (g_gpuNext + 1) % kGpuFrames;
		f.m_count = 0;
		f.m_overflow = false;
		f.m_disjoint->Issue(D3DISSUE_BEGIN);
		g_gpuOpen = &f;
		GpuStamp(kGpu_Start, 0, 0);
	}

	void GpuEnd()
	{
		GpuFrame* const f = g_gpuOpen;
		if (f == 0)
		{
			return;
		}
		g_gpuOpen = 0;
		f->m_stamps[f->m_count++]->Issue(D3DISSUE_END);
		f->m_frequency->Issue(D3DISSUE_END);
		f->m_disjoint->Issue(D3DISSUE_END);
		f->m_pending = true;
	}

	// render states by state (calls, redundant) and the code that set them (return address, calls)
	unsigned __int64 g_stateCalls[256][2];
	struct Caller { DWORD_PTR m_address; unsigned __int64 m_calls; };
	Caller g_stateCallers[512];
	void CountStateCaller(DWORD_PTR address)
	{
		unsigned int h = (static_cast<unsigned int>(address) * 2654435761u) >> 23;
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
		if (GpuSegment* const s = GpuSegmentOpen())
		{
			++s->m_clears;
		}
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
				CountStateCaller(reinterpret_cast<DWORD_PTR>(_ReturnAddress()));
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
		GpuDraw(count);
		return SL_PROBE_ORIGINAL(kApi_DrawPrimitive, DrawPrimitive_t)(d, type, start, count);
	}
	typedef HRESULT (__stdcall* DrawIndexedPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
	HRESULT __stdcall Hook_DrawIndexedPrimitive(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, INT base, UINT minVertex, UINT vertices,
		UINT start, UINT count)
	{
		Timer t(kApi_DrawIndexedPrimitive);
		t.Redundant(false, count);
		GpuDraw(count);
		return SL_PROBE_ORIGINAL(kApi_DrawIndexedPrimitive, DrawIndexedPrimitive_t)(d, type, base, minVertex, vertices, start, count);
	}
	typedef HRESULT (__stdcall* DrawPrimitiveUP_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, const void*, UINT);
	HRESULT __stdcall Hook_DrawPrimitiveUP(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, UINT count, const void* data, UINT stride)
	{
		Timer t(kApi_DrawPrimitiveUP);
		t.Redundant(false, count);
		GpuDraw(count);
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
		GpuDraw(count);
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
		if (index == 0 && surface != 0 && surface != g_gpuTarget)
		{
			g_gpuTarget = surface;
			GpuDescribe(surface, g_gpuTargetWidth, g_gpuTargetHeight, g_gpuTargetFormat);
			GpuStamp(kGpu_Target, _AddressOfReturnAddress(), 0);
		}
		return SL_PROBE_ORIGINAL(kApi_SetRenderTarget, SetRenderTarget_t)(d, index, surface);
	}
	typedef HRESULT (__stdcall* SetDepthStencilSurface_t)(IDirect3DDevice9*, IDirect3DSurface9*);
	HRESULT __stdcall Hook_SetDepthStencilSurface(IDirect3DDevice9* d, IDirect3DSurface9* surface)
	{
		Timer t(kApi_SetDepthStencilSurface);
		UINT width, height;
		GpuDescribe(surface, width, height, g_gpuDepthFormat);
		GpuSegment* const open = GpuSegmentOpen();
		if (open != 0 && open->m_draws == 0 && open->m_clears == 0)
		{
			open->m_depth = g_gpuDepthFormat;
		}
		return SL_PROBE_ORIGINAL(kApi_SetDepthStencilSurface, SetDepthStencilSurface_t)(d, surface);
	}
	typedef HRESULT (__stdcall* StretchRect_t)(IDirect3DDevice9*, IDirect3DSurface9*, const RECT*, IDirect3DSurface9*, const RECT*,
		D3DTEXTUREFILTERTYPE);
	HRESULT __stdcall Hook_StretchRect(IDirect3DDevice9* d, IDirect3DSurface9* a, const RECT* ar, IDirect3DSurface9* b, const RECT* br,
		D3DTEXTUREFILTERTYPE filter)
	{
		Timer t(kApi_StretchRect);
		GpuStamp(kGpu_StretchRect, _AddressOfReturnAddress(), b);
		const HRESULT result = SL_PROBE_ORIGINAL(kApi_StretchRect, StretchRect_t)(d, a, ar, b, br, filter);
		GpuStamp(kGpu_Resume, _AddressOfReturnAddress(), 0);
		return result;
	}
	typedef HRESULT (__stdcall* GetRenderTargetData_t)(IDirect3DDevice9*, IDirect3DSurface9*, IDirect3DSurface9*);
	HRESULT __stdcall Hook_GetRenderTargetData(IDirect3DDevice9* d, IDirect3DSurface9* a, IDirect3DSurface9* b)
	{
		Timer t(kApi_GetRenderTargetData);
		GpuStamp(kGpu_ReadBack, _AddressOfReturnAddress(), a);
		const HRESULT result = SL_PROBE_ORIGINAL(kApi_GetRenderTargetData, GetRenderTargetData_t)(d, a, b);
		GpuStamp(kGpu_Resume, _AddressOfReturnAddress(), 0);
		return result;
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
	bool IsReturnAddress(DWORD_PTR value)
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
		static DWORD_PTR s_stack[kStackScan];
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
#ifdef _M_X64
			const DWORD_PTR stackTop = context.Rsp;
			const DWORD_PTR address = context.Rip;
#else
			const DWORD_PTR stackTop = context.Esp;
			const DWORD_PTR address = context.Eip;
#endif
			if (got)
			{
				// the stack above its top is the thread's own and committed: read without touching the heap
				MEMORY_BASIC_INFORMATION info;
				if (VirtualQuery(reinterpret_cast<void*>(stackTop), &info, sizeof(info)) != 0)
				{
					const DWORD_PTR end = reinterpret_cast<DWORD_PTR>(info.BaseAddress) + info.RegionSize;
					words = static_cast<unsigned int>((end - stackTop) / sizeof(DWORD_PTR));
					if (words > kStackScan)
					{
						words = kStackScan;
					}
					memcpy(s_stack, reinterpret_cast<void*>(stackTop), words * sizeof(DWORD_PTR));
				}
			}
			ResumeThread(g_renderThread);
			if (!got)
			{
				continue;
			}
			Sample& sample = g_samples[g_sampleCount];
			sample.m_eip = address;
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
			// SART_RENDER_PROBE_NOGPU: no GPU timestamps (their queries' cost is then not in the samples)
			char value[4];
			if (GetEnvironmentVariableA("SART_RENDER_PROBE_NOGPU", value, sizeof(value)) != 0)
			{
				g_gpuState = -1;
			}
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
	g_exeStart = reinterpret_cast<DWORD_PTR>(exe) + nt->OptionalHeader.BaseOfCode;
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
	GpuCollect();
	if (inWindow != 0)
	{
		GpuBegin();
	}
	g_frameStartCycles = __rdtsc();
}

void SlRenderProbe_Lock(IDirect3DResource9* buffer, unsigned long flags, unsigned int bytes)
{
	if (g_enabled <= 0 || g_inWindow == 0 || buffer == 0)
	{
		return;
	}
	UINT size = 0;
	if (buffer->GetType() == D3DRTYPE_VERTEXBUFFER)
	{
		D3DVERTEXBUFFER_DESC desc;
		size = static_cast<IDirect3DVertexBuffer9*>(buffer)->GetDesc(&desc) == S_OK ? desc.Size : 0;
	}
	else
	{
		D3DINDEXBUFFER_DESC desc;
		size = static_cast<IDirect3DIndexBuffer9*>(buffer)->GetDesc(&desc) == S_OK ? desc.Size : 0;
	}
	const int kind = (flags & D3DLOCK_DISCARD) != 0 ? kLock_Discard : (flags & D3DLOCK_NOOVERWRITE) != 0 ? kLock_NoOverwrite : kLock_Other;
	InterlockedIncrement64(&g_locks[kind]);
	InterlockedExchangeAdd64(&g_lockBuffer[kind], size);
	InterlockedExchangeAdd64(&g_lockBytes[kind], bytes != 0 ? bytes : size);
	if (kind == kLock_Discard)
	{
		for (unsigned int h = (size * 2654435761u) >> 26, n = 0; n < kLockSizes; ++n, h = (h + 1) % kLockSizes)
		{
			const LONG was = InterlockedCompareExchange(&g_discardSizes[h].m_bytes, static_cast<LONG>(size), 0);
			if (was == 0 || was == static_cast<LONG>(size))
			{
				InterlockedIncrement64(&g_discardSizes[h].m_count);
				break;
			}
		}
	}
}

void SlRenderProbe_FrameEnd()
{
	if (g_enabled <= 0 || g_inWindow == 0)
	{
		return;
	}
	GpuEnd();
	++g_frames;
	g_windowCycles += __rdtsc() - g_frameStartCycles;
}

void SlRenderProbe_DeviceReset()
{
	if (g_enabled > 0)
	{
		memset(&g_shadow, 0, sizeof(g_shadow));
		// the queries are made again after the reset
		GpuRelease();
		g_gpuState = g_gpuState < 0 ? -1 : 0;
		g_gpuTarget = 0;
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
	fprintf(file, "# gpu frames %I64u skipped %I64u dropped %I64u ms/frame %.3f\n", g_gpuFrames, g_gpuSkipped, g_gpuDropped,
		g_gpuFrames != 0 ? g_gpuTotalMs / static_cast<double>(g_gpuFrames) : 0.0);
	fprintf(file, "# G kind ordinal width height target depth caller0 caller1 caller2 ms/frame draws/frame prims/frame clears/frame "
		"seen/frame index\n");
	const double gpuFrames = g_gpuFrames != 0 ? static_cast<double>(g_gpuFrames) : 1.0;
	for (unsigned int i = 0; i < g_gpuKeyCount; ++i)
	{
		const GpuKey& k = g_gpuKeys[i];
		const GpuSegment& s = k.m_segment;
		fprintf(file, "G %u %u %u %u %08lx %08lx %08Ix %08Ix %08Ix %.4f %.1f %.1f %.2f %.3f %.1f\n", s.m_kind, k.m_ordinal, s.m_width,
			s.m_height, s.m_target, s.m_depth, s.m_callers[0], s.m_callers[1], s.m_callers[2], k.m_ms / gpuFrames, k.m_draws / gpuFrames,
			k.m_prims / gpuFrames, k.m_clears / gpuFrames, static_cast<double>(k.m_seen) / gpuFrames,
			k.m_index / static_cast<double>(k.m_seen));
	}
	const char* const lockNames[kLock_Count] = { "discard", "nooverwrite", "other" };
	fprintf(file, "# L kind locks/frame bufferKB/frame lockedKB/frame\n");
	for (int i = 0; i < kLock_Count; ++i)
	{
		fprintf(file, "L %s %.1f %.1f %.1f\n", lockNames[i], g_locks[i] / frames, g_lockBuffer[i] / 1024.0 / frames,
			g_lockBytes[i] / 1024.0 / frames);
	}
	for (int i = 0; i < kLockSizes; ++i)
	{
		if (g_discardSizes[i].m_bytes != 0)
		{
			fprintf(file, "D %ld %.1f\n", g_discardSizes[i].m_bytes, g_discardSizes[i].m_count / frames);
		}
	}
	// modules, for the samples outside the game
	const DWORD_PTR exeBase = reinterpret_cast<DWORD_PTR>(GetModuleHandleA(0));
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
			fprintf(file, "C %08Ix %.1f\n", g_stateCallers[i].m_address, g_stateCallers[i].m_calls / frames);
		}
	}
	fprintf(file, "# exe %08Ix\n", exeBase);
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
			fprintf(file, "M %08Ix %s\n", reinterpret_cast<DWORD_PTR>(module), slash != 0 ? slash + 1 : name);			last = module;
		}
		fprintf(file, "S %08Ix %08Ix", reinterpret_cast<DWORD_PTR>(module), sample.m_eip);
		for (int k = 0; k < kStackDepth && sample.m_callers[k] != 0; ++k)
		{
			fprintf(file, " %08Ix", sample.m_callers[k]);
		}
		fprintf(file, "\n");
	}
	fclose(file);
}

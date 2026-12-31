#include "SlMotionVectors.h"
#include "SlMotionProgram.h"
#include "SlModelInstanceData.h"
#include "SlSceneGBufferTask.h"
#include "SlSceneModel.h"
#include "SlSceneSortList.h"
#include "SlUpscaling.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlModel/Common/SlCamera.h"
#include "SlModel/Common/SlModel.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include <d3dcompiler.h>
#include <windows.h>
#include <d3d9.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unordered_map>
#include <vector>

// Not in the original game. Everything still in the world moves on the screen only with the camera, so the whole picture
// first gets the motion its depth and the two frames' cameras give. Then the models that moved, or whose vertices do (a
// skin, plants in the wind, cards that face the camera), are drawn again with programs made from their own
// (SlMotionProgram), only where their depth is the scene's. Each view keeps its own previous frame: the camera, the
// models' matrices and those of their parts. After a frame a view didn't draw there is no previous one, and no motion.

bool SlMotionVectors::s_drawing = false;
const void* SlMotionVectors::s_pCommand = 0;
unsigned int SlMotionVectors::s_statModels = 0;
unsigned int SlMotionVectors::s_statStill = 0;
unsigned int SlMotionVectors::s_statDrawn = 0;
unsigned int SlMotionVectors::s_statUnmade = 0;
SlSceneGBufferTask* SlMotionVectors::s_pTask = 0;

namespace
{
	enum { kViewRegisters = 15, kViewRegister = 131, kWorldRegister = 128, kViewProjection = 28 };  // (the view buffer's layout: SlModelLibrary)
	enum { kDepthStage = 13, kSolidStage = 14, kPictureStage = 15, kPreviousStream = 4 };
	enum { kRowsRegister = 212, kJitterRegister = 216 };  // (the pixel shaders': past every constant buffer of the engine's)

	struct PartKey
	{
		const void* m_pEntity;
		const void* m_pCommand;
		unsigned int m_index;
		bool operator==(const PartKey& other) const
		{
			return m_pEntity == other.m_pEntity && m_pCommand == other.m_pCommand && m_index == other.m_index;
		}
	};
	struct PartHash
	{
		size_t operator()(const PartKey& key) const
		{
			return (reinterpret_cast<size_t>(key.m_pEntity) >> 4) * 31 + (reinterpret_cast<size_t>(key.m_pCommand) >> 2) * 17 + key.m_index;
		}
	};
	struct Matrix
	{
		float m[16];
	};

	struct View
	{
		const SlSceneGBufferTask* m_pTask;
		unsigned int m_frame;                                          // the display frame it was last drawn in
		float m_camera[kViewRegisters * 4];                            // that frame's view constants
		float m_place[16];                                             // its view matrix
		float m_jitter[2];                                             // and its jitter (SlUpscaling), which is in them
		std::unordered_map<const void*, Matrix> m_entities[2];         // by the frame's parity (m_current)
		std::unordered_map<PartKey, Matrix, PartHash> m_parts[2];
		unsigned int m_current;
		IDirect3DTexture9* m_pTarget;
		IDirect3DTexture9* m_pDepth;
		IDirect3DTexture9* m_pReactive;
		unsigned int m_width;
		unsigned int m_height;
	};
	enum { kMostViews = SlMotionVectors::kMostViews };
	View g_views[kMostViews];

	struct Program
	{
		IDirect3DVertexShader9* m_pShaders[2];  // with the previous frame's vertices as an input, and without
		bool m_animated;
	};
	std::unordered_map<IDirect3DVertexShader9*, Program> g_programs;             // by the game's program (kept, so none takes its place)
	std::unordered_map<IDirect3DVertexDeclaration9*, IDirect3DVertexDeclaration9*> g_declarations;  // likewise
	std::unordered_map<SlVertexStream* const*, unsigned int> g_staleVertices;    // the frame they have no previous ones in
	IDirect3DVertexShader9* g_quadShader = 0;
	IDirect3DPixelShader9* g_cameraShader = 0;
	IDirect3DPixelShader9* g_modelShader = 0;
	bool g_broken = false;

	// the model being drawn
	View* g_pView = 0;
	const void* g_pEntity = 0;
	Matrix g_entity;
	Matrix g_previousEntity;
	bool g_entityMoved;
	bool g_meshAnimated;

	const char kQuadSource[] =
		"struct Out { float4 pos : POSITION; float2 uv : TEXCOORD0; float2 clip : TEXCOORD1; };\n"
		"Out main(float4 pos : POSITION, float2 uv : TEXCOORD0, float2 clip : TEXCOORD1) { Out o; o.pos = pos; o.uv = uv; o.clip = clip; return o; }\n";
	// (the motion ends past the picture's edge, where nothing was: a point beside the camera would have an endless one)
	// (the third channel tells the models' pixels from the camera's, for the tests)
	const char kCameraSource[] =
		"sampler depths : register(s13); sampler solids : register(s14); sampler pictures : register(s15); float4 row0 : register(c212); float4 row1 : register(c213); float4 row2 : register(c214); float4 row3 : register(c215); float4 jitter : register(c216);\n"
		"float4 main(float2 uv : TEXCOORD0, float2 clip : TEXCOORD1, out float4 depth : COLOR1, out float4 reactive : COLOR2) : COLOR0\n"
		"{\n"
		"	depth = tex2Dlod(depths, float4(uv, 0, 0)).x;\n"
		"	float3 solid = tex2Dlod(solids, float4(uv, 0, 0)).rgb;\n"
		"	float3 picture = tex2Dlod(pictures, float4(uv, 0, 0)).rgb;\n"
		"	float3 change = abs(picture - solid);\n"
		"	float3 most = max(picture, solid);\n"
		"	reactive = min(max(change.r, max(change.g, change.b)) / (max(most.r, max(most.g, most.b)) + 0.02), 0.9);\n"
		"	float4 was = clip.x * row0 + clip.y * row1 + depth.x * row2 + row3;\n"
		"	return was.w > 1e-6 ? float4(clamp((was.xy / was.w - clip + jitter.xy) * float2(0.5, -0.5), -2, 2), 0, 1) : float4(0, 0, 0, 1);\n"
		"}\n";
	const char kModelSource[] =
		"float4 jitter : register(c216);\n"
		"float4 main(float4 now : TEXCOORD0, float4 was : TEXCOORD1) : COLOR0\n"
		"{\n"
		"	return was.w > 1e-6 ? float4(clamp((was.xy / was.w - now.xy / now.w + jitter.xy) * float2(0.5, -0.5), -2, 2), 1, 1) : float4(0, 0, 1, 1);\n"
		"}\n";

	// (always drawn for the tests: SART_MOTIONDUMP, below)
	bool IsWanted()
	{
		static const bool s_test = GetEnvironmentVariableA("SART_MOTIONDUMP", 0, 0) != 0;
		return SlUpscaling::NeedsMotion() || s_test;
	}

	template <typename T> void Release(T*& object)
	{
		if (object != 0)
		{
			object->Release();
			object = 0;
		}
	}

	ID3DBlob* Compile(const char* source, const char* profile)
	{
		ID3DBlob* code = 0;
		ID3DBlob* errors = 0;
		if (D3DCompile(source, strlen(source), 0, 0, 0, "main", profile, 0, 0, &code, &errors) != S_OK && errors != 0)
		{
			OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
		}
		Release(errors);
		return code;
	}

	bool MakeShaders(IDirect3DDevice9* device)
	{
		if (g_modelShader == 0 && !g_broken)
		{
			ID3DBlob* quad = Compile(kQuadSource, "vs_3_0");
			ID3DBlob* camera = Compile(kCameraSource, "ps_3_0");
			ID3DBlob* model = Compile(kModelSource, "ps_3_0");
			g_broken = quad == 0 || camera == 0 || model == 0 ||
				device->CreateVertexShader(static_cast<const DWORD*>(quad->GetBufferPointer()), &g_quadShader) != D3D_OK ||
				device->CreatePixelShader(static_cast<const DWORD*>(camera->GetBufferPointer()), &g_cameraShader) != D3D_OK ||
				device->CreatePixelShader(static_cast<const DWORD*>(model->GetBufferPointer()), &g_modelShader) != D3D_OK;
			Release(quad);
			Release(camera);
			Release(model);
		}
		return !g_broken;
	}

	const Program& GetProgram(IDirect3DDevice9* device, IDirect3DVertexShader9* shader)
	{
		const std::unordered_map<IDirect3DVertexShader9*, Program>::iterator found = g_programs.find(shader);
		if (found != g_programs.end())
		{
			return found->second;
		}
		Program program = {};
		if (shader != 0)
		{
			shader->AddRef();
			UINT size = 0;
			shader->GetFunction(0, &size);
			std::vector<unsigned long> code(size / 4 + 1);
			if (size != 0 && shader->GetFunction(&code[0], &size) == D3D_OK)
			{
				for (unsigned int i = 0; i < 2; ++i)
				{
					SlMotionProgram made;
					if (made.Build(&code[0], i == 0))
					{
						device->CreateVertexShader(&made.m_code[0], &program.m_pShaders[i]);
						program.m_animated = made.m_animated;
					}
				}
			}
		}
		return g_programs[shader] = program;
	}

	// a mesh's declaration with the previous frame's position from a stream of its own
	IDirect3DVertexDeclaration9* GetDeclaration(IDirect3DDevice9* device, IDirect3DVertexDeclaration9* declaration)
	{
		const std::unordered_map<IDirect3DVertexDeclaration9*, IDirect3DVertexDeclaration9*>::iterator found = g_declarations.find(declaration);
		if (found != g_declarations.end())
		{
			return found->second;
		}
		IDirect3DVertexDeclaration9* made = 0;
		D3DVERTEXELEMENT9 elements[MAXD3DDECLLENGTH + 2];
		UINT count = 0;
		if (declaration->GetDeclaration(elements, &count) == D3D_OK && count != 0 && count <= MAXD3DDECLLENGTH)
		{
			for (UINT i = 0; i + 1 < count; ++i)
			{
				if (elements[i].Usage == D3DDECLUSAGE_POSITION && elements[i].UsageIndex == 0 && elements[i].Stream == 0)
				{
					elements[count] = elements[count - 1];
					elements[count - 1] = elements[i];
					elements[count - 1].Stream = kPreviousStream;
					elements[count - 1].UsageIndex = 1;
					device->CreateVertexDeclaration(elements, &made);
					break;
				}
			}
		}
		declaration->AddRef();
		return g_declarations[declaration] = made;
	}

	void SetState(SlRenderContext& context, D3DRENDERSTATETYPE state, DWORD value)
	{
		// (through the engine's record of them, so its next material puts back what it needs)
		if (context.m_renderStates[state] != value)
		{
			context.m_renderStates[state] = value;
			context.m_pDevice->SetRenderState(state, value);
		}
	}

	// the states changed here: put back after, or whatever is drawn next (the next view's solid scene) would go without its
	// depth. A material only sets the states that differ from the last one's
	const D3DRENDERSTATETYPE kStates[] = { D3DRS_ZENABLE, D3DRS_ZFUNC, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
		D3DRS_ALPHABLENDENABLE, D3DRS_CULLMODE, D3DRS_COLORWRITEENABLE, D3DRS_COLORWRITEENABLE1, D3DRS_COLORWRITEENABLE2 };
	const unsigned int kStateCount = sizeof(kStates) / sizeof(kStates[0]);

	// row vectors, as the engine's
	void Multiply(double* out, const double* a, const double* b)
	{
		for (int r = 0; r < 4; ++r)
		{
			for (int c = 0; c < 4; ++c)
			{
				out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + a[r * 4 + 3] * b[12 + c];
			}
		}
	}

	bool Invert(double* out, const double* in)
	{
		double work[4][8];
		for (int r = 0; r < 4; ++r)
		{
			for (int c = 0; c < 8; ++c)
			{
				work[r][c] = c < 4 ? in[r * 4 + c] : (c - 4 == r ? 1.0 : 0.0);
			}
		}
		for (int c = 0; c < 4; ++c)
		{
			int pivot = c;
			for (int r = c + 1; r < 4; ++r)
			{
				if (fabs(work[r][c]) > fabs(work[pivot][c]))
				{
					pivot = r;
				}
			}
			if (work[pivot][c] == 0.0)
			{
				return false;
			}
			for (int k = 0; k < 8; ++k)
			{
				const double swapped = work[c][k];
				work[c][k] = work[pivot][k];
				work[pivot][k] = swapped;
			}
			const double scale = 1.0 / work[c][c];
			for (int k = 0; k < 8; ++k)
			{
				work[c][k] *= scale;
			}
			for (int r = 0; r < 4; ++r)
			{
				if (r != c)
				{
					const double times = work[r][c];
					for (int k = 0; k < 8; ++k)
					{
						work[r][k] -= times * work[c][k];
					}
				}
			}
		}
		for (int r = 0; r < 4; ++r)
		{
			for (int c = 0; c < 4; ++c)
			{
				out[r * 4 + c] = work[r][c + 4];
			}
		}
		return true;
	}

	// the constants keep matrices turned over (a column to a register)
	void FromConstants(double* out, const float* constants)
	{
		for (int r = 0; r < 4; ++r)
		{
			for (int c = 0; c < 4; ++c)
			{
				out[r * 4 + c] = constants[c * 4 + r];
			}
		}
	}

	void ToDouble(double* out, const Matrix& in)
	{
		for (int i = 0; i < 16; ++i)
		{
			out[i] = in.m[i];
		}
	}

	View* GetView(IDirect3DDevice9* device, const SlSceneGBufferTask* task, unsigned int width, unsigned int height)
	{
		View* view = &g_views[0];
		for (unsigned int i = 0; i < kMostViews; ++i)
		{
			if (g_views[i].m_pTask == task)
			{
				view = &g_views[i];
				break;
			}
			if (g_views[i].m_frame < view->m_frame)
			{
				view = &g_views[i];
			}
		}
		if (view->m_pTask != task)
		{
			view->m_pTask = task;
			view->m_frame = 0;
		}
		if (view->m_pTarget == 0 || view->m_width != width || view->m_height != height)
		{
			Release(view->m_pTarget);
			Release(view->m_pDepth);
			Release(view->m_pReactive);
			view->m_width = width;
			view->m_height = height;
			if (device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &view->m_pTarget, 0) != D3D_OK ||
				device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R32F, D3DPOOL_DEFAULT, &view->m_pDepth, 0) != D3D_OK ||
				device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R16F, D3DPOOL_DEFAULT, &view->m_pReactive, 0) != D3D_OK)
			{
				Release(view->m_pTarget);
				Release(view->m_pDepth);
				return 0;
			}
		}
		return view;
	}

	void DrawCamera(SlRenderContext& context, const View& view, const float* camera, const float* previous, IDirect3DBaseTexture9* depth,
		IDirect3DBaseTexture9* solid, IDirect3DBaseTexture9* picture)
	{
		IDirect3DDevice9* const device = context.m_pDevice;
		double now[16];
		double was[16];
		double back[16];
		double moved[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
		FromConstants(now, camera + kViewProjection);
		FromConstants(was, previous + kViewProjection);
		if (memcmp(camera + kViewProjection, previous + kViewProjection, 64) != 0 && Invert(back, now))
		{
			Multiply(moved, back, was);
		}
		float rows[16];
		for (int i = 0; i < 16; ++i)
		{
			rows[i] = static_cast<float>(moved[i]);
		}
		SetState(context, D3DRS_ZENABLE, D3DZB_FALSE);
		SetState(context, D3DRS_CULLMODE, D3DCULL_NONE);
		device->SetVertexShader(g_quadShader);
		device->SetPixelShader(g_cameraShader);
		device->SetPixelShaderConstantF(kRowsRegister, rows, 4);
		device->SetTexture(kDepthStage, depth);
		device->SetTexture(kSolidStage, solid);
		device->SetTexture(kPictureStage, solid != 0 ? picture : 0);
		for (DWORD stage = kDepthStage; stage <= kPictureStage; ++stage)
		{
			device->SetSamplerState(stage, D3DSAMP_MINFILTER, D3DTEXF_POINT);
			device->SetSamplerState(stage, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
			device->SetSamplerState(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
			device->SetSamplerState(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			device->SetSamplerState(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			device->SetSamplerState(stage, D3DSAMP_SRGBTEXTURE, FALSE);
		}
		device->SetFVF(D3DFVF_XYZW | D3DFVF_TEX2);
		struct Vertex
		{
			float x, y, z, w, u, v, clipX, clipY;
		};
		// the corners moved by half a pixel, so each pixel reads its own texel (Direct3D 9's pixel centres); the place a
		// pixel has is its corner's, where the geometry was sampled
		const float halfX = 1.0f / static_cast<float>(view.m_width);
		const float halfY = 1.0f / static_cast<float>(view.m_height);
		Vertex quad[4];
		for (int i = 0; i < 4; ++i)
		{
			const float u = static_cast<float>(i & 1);
			const float v = static_cast<float>(i >> 1);
			const float x = u * 2.0f - 1.0f - halfX;
			const float y = 1.0f - v * 2.0f + halfY;
			const Vertex corner = { x, y, 0.0f, 1.0f, u, v, x, y };
			quad[i] = corner;
		}
		device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
		device->SetTexture(kDepthStage, 0);
		device->SetTexture(kSolidStage, 0);
		device->SetTexture(kPictureStage, 0);
	}

	// whether the camera jumped to another place (a cut) between two view matrices: further than any racer goes in a frame,
	// or turned by more than 60 degrees
	bool IsCut(const float* now, const float* was)
	{
		float distance = 0.0f;
		float turned = 0.0f;
		for (int axis = 0; axis < 3; ++axis)
		{
			float place = 0.0f;
			for (int c = 0; c < 3; ++c)
			{
				place += now[12 + c] * now[axis * 4 + c] - was[12 + c] * was[axis * 4 + c];
			}
			distance += place * place;
			turned += now[axis * 4 + 2] * was[axis * 4 + 2];
		}
		return distance > 30.0f * 30.0f || turned < 0.5f;
	}

	// whether a part turned so far in one frame that what it shows now was out of sight before (a wheel at speed)
	bool IsSpinning(const Matrix& now, const Matrix& was)
	{
		float trace = 0.0f;
		for (int r = 0; r < 12; r += 4)
		{
			const float* const a = now.m + r;
			const float* const b = was.m + r;
			const float lengths = (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) * (b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
			if (lengths <= 0.0f)
			{
				return false;
			}
			trace += (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / sqrtf(lengths);
		}
		return trace < 1.0f + 2.0f * 0.94f;  // (1 + 2 cos(angle): 20 degrees)
	}

	// whether a model's vertices can move while its matrix doesn't
	bool IsAnimated(IDirect3DDevice9* device, const SlModel& model, unsigned int technique)
	{
		if (model.m_pBones != 0)
		{
			return true;
		}
		for (unsigned int i = 0; i < model.m_materialCount; ++i)
		{
			const SlMaterial2* const material = model.m_pMaterials[i].Get();
			const SlShader* const shader = material != 0 ? material->m_shader.Get() : 0;
			if (shader != 0 && technique < shader->m_entryCount && shader->m_pEntries[technique].m_passCount != 0 &&
				GetProgram(device, shader->m_pVertexPrograms[shader->m_pEntries[technique].m_pPasses[0].m_vertexProgram].m_pVertexShader).m_animated)
			{
				return true;
			}
		}
		return false;
	}

	// SART_MOTIONDUMP=directory: two frames in a row, now and then, with their pictures and their motion, for
	// tests\check_motion.py
	void DumpTexture(IDirect3DDevice9* device, IDirect3DTexture9* texture, FILE* file)
	{
		IDirect3DSurface9* surface = 0;
		IDirect3DSurface9* copy = 0;
		D3DSURFACE_DESC desc;
		D3DLOCKED_RECT locked;
		texture->GetSurfaceLevel(0, &surface);
		surface->GetDesc(&desc);
		if (desc.Format == D3DFMT_A16B16G16R16F && device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &copy, 0) == D3D_OK &&
			device->GetRenderTargetData(surface, copy) == D3D_OK && copy->LockRect(&locked, 0, D3DLOCK_READONLY) == D3D_OK)
		{
			fwrite(&desc.Width, 4, 1, file);
			fwrite(&desc.Height, 4, 1, file);
			for (UINT y = 0; y < desc.Height; ++y)
			{
				fwrite(static_cast<const char*>(locked.pBits) + y * locked.Pitch, 8, desc.Width, file);
			}
			copy->UnlockRect();
		}
		Release(copy);
		Release(surface);
	}

	void Dump(SlRenderContext& context, const View& view, const SlResPtr<SlTexture>& picture, const float* jitter)
	{
		static char s_directory[MAX_PATH];
		static const DWORD s_length = GetEnvironmentVariableA("SART_MOTIONDUMP", s_directory, sizeof(s_directory));
		static unsigned int s_first = SlDisplay::ms_uDisplayFrameID;
		const unsigned int frame = SlDisplay::ms_uDisplayFrameID - s_first;
		if (s_length == 0 || s_length >= sizeof(s_directory))
		{
			return;
		}
		if (frame % 150 < 2)
		{
			char name[MAX_PATH + 40];
			sprintf_s(name, "%s\\%05u_%u.motion", s_directory, frame, static_cast<unsigned int>(&view - g_views));
			FILE* file = 0;
			if (fopen_s(&file, name, "wb") == 0)
			{
				const unsigned int stats[] = { SlMotionVectors::s_statModels, SlMotionVectors::s_statStill, SlMotionVectors::s_statDrawn, SlMotionVectors::s_statUnmade };
				fwrite(stats, sizeof(stats), 1, file);
				fwrite(jitter, 4, 2, file);
				DumpTexture(context.m_pDevice, picture.Get()->m_platform.m_p2D, file);
				DumpTexture(context.m_pDevice, view.m_pTarget, file);
				fclose(file);
			}
		}
	}
}

void SlMotionVectors::NoteVertices(SlVertexStream* const* buffers, bool previous)
{
	if (previous || !IsWanted())
	{
		return;
	}
	if (g_staleVertices.size() > 4096)
	{
		g_staleVertices.clear();
	}
	g_staleVertices[buffers] = SlDisplay::ms_uDisplayFrameID;
}

bool SlMotionVectors::SetMesh(SlRenderContext& context, const SlModelDrawState& state, const SlMeshCullTree& mesh)
{
	IDirect3DDevice9* const device = context.m_pDevice;
	const Program& program = GetProgram(device, context.m_pVertexShader);
	unsigned int variant = 1;
	if (state.m_pDynamicBuffers != 0 && (mesh.m_pMorphData != 0 || mesh.m_pSkinWeights != 0) && state.m_pPreviousDynamicBuffers != state.m_pDynamicBuffers &&
		state.m_pPreviousDynamicBuffers[0] != 0 && program.m_pShaders[0] != 0)
	{
		const std::unordered_map<SlVertexStream* const*, unsigned int>::const_iterator stale = g_staleVertices.find(state.m_pDynamicBuffers);
		IDirect3DVertexDeclaration9* const declaration = GetDeclaration(device, mesh.m_pDeclaration->m_platform.m_pDeclaration);
		if (declaration != 0 && (stale == g_staleVertices.end() || stale->second != SlDisplay::ms_uDisplayFrameID))
		{
			device->SetVertexDeclaration(declaration);
			state.m_pPreviousDynamicBuffers[0]->m_platform.Set(context, kPreviousStream, SlResPtr<SlVertexDeclaration>(mesh.m_pDeclaration), 0);
			variant = 0;
		}
	}
	if (program.m_pShaders[variant] == 0 || mesh.m_instanced != 0)
	{
		++s_statUnmade;
		return false;
	}
	g_meshAnimated = program.m_animated || variant == 0;
	device->SetVertexShader(program.m_pShaders[variant]);
	device->SetPixelShader(g_modelShader);
	SetState(context, D3DRS_ZENABLE, D3DZB_TRUE);
	SetState(context, D3DRS_ZFUNC, D3DCMP_EQUAL);
	SetState(context, D3DRS_ZWRITEENABLE, FALSE);
	SetState(context, D3DRS_STENCILENABLE, FALSE);
	SetState(context, D3DRS_ALPHATESTENABLE, FALSE);
	SetState(context, D3DRS_ALPHABLENDENABLE, FALSE);
	SetState(context, D3DRS_COLORWRITEENABLE, 0xF);
	return true;
}

bool SlMotionVectors::SetInstance(SlRenderContext& context, unsigned int index, const SlSimdMath::SlMatrix4& matrix)
{
	const PartKey key = { g_pEntity, s_pCommand, index };
	Matrix now;
	memcpy(&now, &matrix, sizeof(now));
	g_pView->m_parts[g_pView->m_current][key] = now;
	const std::unordered_map<PartKey, Matrix, PartHash>& parts = g_pView->m_parts[g_pView->m_current ^ 1];
	const std::unordered_map<PartKey, Matrix, PartHash>::const_iterator found = parts.find(key);
	Matrix was = now;
	if (found != parts.end() && !IsSpinning(now, found->second))
	{
		was = found->second;
	}
	else if (g_entityMoved)
	{
		// not drawn the frame before (it stood still, or another level of detail was), or a wheel, whose light and shade
		// stay where they are: moved as the whole model did
		double entity[16];
		double back[16];
		double previous[16];
		double part[16];
		double local[16];
		ToDouble(entity, g_entity);
		ToDouble(previous, g_previousEntity);
		ToDouble(part, now);
		if (Invert(back, entity))
		{
			double moved[16];
			Multiply(local, part, back);
			Multiply(moved, local, previous);
			for (int i = 0; i < 16; ++i)
			{
				was.m[i] = static_cast<float>(moved[i]);
			}
		}
	}
	if (!g_meshAnimated && memcmp(&was, &now, sizeof(was)) == 0)
	{
		return false;
	}
	float constants[12];
	SlSimdMath::SlMatrix4 previousMatrix;
	memcpy(&previousMatrix, &was, sizeof(was));
	SlMatrix4_StoreTransposed3x4(constants, previousMatrix);
	context.m_pDevice->SetVertexShaderConstantF(kWorldRegister + SlMotionProgram::kMovedBy, constants, 3);
	++s_statDrawn;
	return true;
}

bool SlMotionVectors::Draw(SlRenderContext& context, const SlResPtr<SlTexture>& depth, const SlResPtr<SlTexture>& picture,
	const SlResPtr<SlTexture>& solid, SlMotionPicture& made)
{
	SlSceneGBufferTask* const task = s_pTask;
	s_pTask = 0;
	if (!IsWanted() || task == 0 || depth.Get() == 0 || task->m_renderTarget.m_depth.Get() != depth.Get() || context.m_deviceLost != 0 ||
		!MakeShaders(context.m_pDevice))
	{
		return false;
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	View* const view = GetView(device, task, depth.Get()->m_width, depth.Get()->m_height);
	if (view == 0)
	{
		return false;
	}
	const unsigned int frame = SlDisplay::ms_uDisplayFrameID;
	const bool continued = view->m_frame + 1 == frame;
	view->m_frame = frame;
	view->m_current ^= 1;
	std::unordered_map<const void*, Matrix>& entities = view->m_entities[view->m_current];
	std::unordered_map<const void*, Matrix>& previousEntities = view->m_entities[view->m_current ^ 1];
	entities.clear();
	view->m_parts[view->m_current].clear();
	if (!continued)
	{
		previousEntities.clear();
		view->m_parts[view->m_current ^ 1].clear();
	}
	s_statModels = 0;
	s_statStill = 0;
	s_statDrawn = 0;
	s_statUnmade = 0;

	SlRenderTarget previousTarget = context.m_renderTarget;
	IDirect3DSurface9* surface = 0;
	view->m_pTarget->GetSurfaceLevel(0, &surface);
	for (DWORD i = 1; i < 4; ++i)
	{
		device->SetRenderTarget(i, 0);
	}
	device->SetDepthStencilSurface(0);
	device->SetRenderTarget(0, surface);  // (its whole size becomes the viewport and the scissor)
	surface->Release();
	view->m_pDepth->GetSurfaceLevel(0, &surface);
	device->SetRenderTarget(1, surface);
	surface->Release();
	view->m_pReactive->GetSurfaceLevel(0, &surface);
	device->SetRenderTarget(2, surface);
	surface->Release();

	SlSceneCamera* const camera = task->m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, camera->m_viewMatrix);
	camera->m_pCamera->Set(context);
	float constants[kViewRegisters * 4];
	memcpy(constants, context.m_buffers[SlModelLibrary::kSlot_View].Get()->m_pData, sizeof(constants));
	float previous[kViewRegisters * 4];
	memcpy(previous, continued ? view->m_camera : constants, sizeof(previous));
	memcpy(view->m_camera, constants, sizeof(constants));
	// the jitter's own change is no motion: how much further the picture is moved now than it was
	const float jitter[4] = { continued ? SlUpscaling::s_jitterX - view->m_jitter[0] : 0.0f,
		continued ? SlUpscaling::s_jitterY - view->m_jitter[1] : 0.0f, 0.0f, 0.0f };
	view->m_jitter[0] = SlUpscaling::s_jitterX;
	view->m_jitter[1] = SlUpscaling::s_jitterY;
	device->SetPixelShaderConstantF(kJitterRegister, jitter, 1);
	float place[16];
	memcpy(place, &camera->m_viewMatrix, sizeof(place));
	made.m_continued = continued && !IsCut(place, view->m_place);
	memcpy(view->m_place, place, sizeof(place));

	DWORD states[kStateCount];
	for (unsigned int i = 0; i < kStateCount; ++i)
	{
		states[i] = context.m_renderStates[kStates[i]];
	}
	SlRenderStateManager::PushState(context, task->m_renderState, 1);
	SetState(context, D3DRS_ZWRITEENABLE, FALSE);
	SetState(context, D3DRS_STENCILENABLE, FALSE);
	SetState(context, D3DRS_ALPHATESTENABLE, FALSE);
	SetState(context, D3DRS_ALPHABLENDENABLE, FALSE);
	SetState(context, D3DRS_COLORWRITEENABLE, 0xF);
	SetState(context, D3DRS_COLORWRITEENABLE1, 0xF);
	SetState(context, D3DRS_COLORWRITEENABLE2, 0xF);
	DrawCamera(context, *view, constants, previous, depth.Get()->m_platform.m_pTexture,
		solid.Get() != 0 ? solid.Get()->m_platform.m_pTexture : 0, picture.Get()->m_platform.m_pTexture);
	device->SetRenderTarget(1, 0);
	device->SetRenderTarget(2, 0);

	IDirect3DSurface9* const depthSurface = depth.Get()->m_platform.GetSurfaceLevel(context, 0, 0);
	device->SetDepthStencilSurface(depthSurface);
	if (depthSurface != 0)
	{
		depthSurface->Release();
	}
	device->SetVertexShaderConstantF(kViewRegister + SlMotionProgram::kMovedBy, previous, kViewRegisters);
	s_drawing = true;
	g_pView = view;
	const SlSceneSortList& list = *task->m_pSortList;
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		const SlSceneSortEntry* const entry = list.GetSorted(i);
		SlSceneEntity* const entity = entry->m_pEntity;
		if (entity == 0 || entity->Is(SlSceneModel::ClassId()) == 0 || entity->NeedsProcess() != 0)
		{
			continue;
		}
		++s_statModels;
		SlSceneModel* const sceneModel = static_cast<SlSceneModel*>(entity);
		memcpy(&g_entity, &sceneModel->m_matrix, sizeof(g_entity));
		entities[entity] = g_entity;
		const std::unordered_map<const void*, Matrix>::const_iterator found = previousEntities.find(entity);
		g_previousEntity = found != previousEntities.end() ? found->second : g_entity;
		g_entityMoved = memcmp(&g_previousEntity, &g_entity, sizeof(g_entity)) != 0;
		SlModel* const model = sceneModel->m_model.Get();
		if (model == 0 || (!g_entityMoved && !IsAnimated(device, *model, task->m_renderMode)))
		{
			++s_statStill;
			continue;
		}
		g_pEntity = entity;
		SlModelInstanceData record;
		SlSimdMath::CopyMatrix(record.m_matrix, sceneModel->m_matrix);
		record.m_cull = static_cast<unsigned short>(sceneModel->m_viewState);
		record.m_mask = sceneModel->m_passFlags & task->m_modelMask;
		record.m_selectorWord = sceneModel->m_lod;
		model->m_platform.RenderInstances(context, 1, &record, task->m_renderMode);
	}
	s_drawing = false;
	device->SetStreamSource(kPreviousStream, 0, 0, 0);
	device->SetVertexShader(context.m_pVertexShader);
	device->SetPixelShader(context.m_pPixelShader);
	SlRenderStateManager::PopState(context, 1);
	for (unsigned int i = 0; i < kStateCount; ++i)
	{
		SetState(context, kStates[i], states[i]);
	}
	SlRenderer::SetRenderTarget(context, previousTarget, 0, 1);
	Dump(context, *view, picture, jitter);
	made.m_pMotion = view->m_pTarget;
	made.m_pDepth = view->m_pDepth;
	made.m_pReactive = view->m_pReactive;
	made.m_pCamera = camera->m_pCamera.Get();
	made.m_view = static_cast<unsigned int>(view - g_views);
	return true;
}

void SlMotionVectors::ReleaseRenderTargetsForResize()
{
	s_pTask = 0;
	for (unsigned int i = 0; i < kMostViews; ++i)
	{
		Release(g_views[i].m_pTarget);
		Release(g_views[i].m_pDepth);
		Release(g_views[i].m_pReactive);
		g_views[i].m_pTask = 0;
		g_views[i].m_frame = 0;
	}
}

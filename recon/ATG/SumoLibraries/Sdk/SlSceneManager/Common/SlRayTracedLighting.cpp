#include "SlRayTracedLighting.h"
#include "ExternalLibraries/dxvk/SlRayTracing.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlModel/Common/SlCamera.h"
#include "SlModel/Common/SlModel.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlSceneCamera.h"
#include "SlSceneDeferredShadingTask.h"
#include "SlSceneGBufferTask.h"
#include "SlSceneManager.h"
#include "SlSceneModel.h"
#include "SlScenePSSMMaskTask.h"
#include "SlScenePSSMTask.h"
#include "SlSceneLight.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SlSceneSphereTree.h"
#include "SlSceneSphereTreeCallback.h"
#include <d3d9.h>
#include <math.h>
#include <mutex>
#include <unordered_map>
#include <vector>

// Not in the original game. The casters are the shadow maps': the models of the shadow camera's layers, gone through with
// the same render commands, which give the same level of detail as the scene's, but all of them, wherever they are. A mesh
// is given to the GPU once; one whose vertices move (a skin, a morph) again each frame, from the buffer it is drawn from.
// A material whose shadow has holes (leaves, fences, nets) is known by its shadow pass's programs, which all do the same:
// drop the pixel where one texture's alpha is below a constant. What is drawn is often not what casts: walls that never see
// the sun don't, and some models have a simpler one that does. So the meshes for the ambient occlusion and the reflections are
// gone through on their own. Their colours come from the programs they are drawn with, by the names of their parameters.
// The light the scene gives itself is that of the probes around each view's camera (SlRayBounced). Each is traced again a few times a second,
// however many pictures there are, and goes on from what it was; those that come into the grids first. The track's volumes, which were made
// with the game, still say how bright the sky is (their top, above everything), and light what is beyond the probes.

unsigned int SlRayTracedLighting::s_shadows = 0;
unsigned int SlRayTracedLighting::s_occlusion = 0;
unsigned int SlRayTracedLighting::s_reflections = 0;
unsigned int SlRayTracedLighting::s_bounced = 0;
float SlRayTracedLighting::s_testStep = 0.0f;
bool SlRayTracedLighting::s_gathering = false;
unsigned int SlRayTracedLighting::s_statLeftOut = 0;
unsigned int SlRayTracedLighting::s_statDrawn = 0;
unsigned int SlRayTracedLighting::s_statLamps = 0;

namespace
{
	const unsigned int kMostNewTriangles = 1000000;  // given to the GPU in a frame: the rest cast from the next one
	const float kSunRadius = 0.01f;                  // in the sky, as a tangent: about twice the real sun's
	const float kLampsReach = 200.0f;                // from the camera: how near the light of a lamp has to come to be reflected
	const float kOcclusionRadius = 4.0f;             // world units: what is farther keeps no light from all around away
	const double kKeptSeconds = 5.0;                 // a mesh that moves is kept this long undrawn
	const double kLookSeconds = 0.15;                // how long what an entity that stays as it is gives the rays is taken to be the same, about
	const double kLiveSeconds = 1.0;                 // after a change it is looked at for every view for this long
	const float kPoseSecondsPerUnit = 0.0005f;       // and a skin out of view is posed again after this times how far away it is

	// the holes in a material's shadows
	struct Holes
	{
		const SlShaderPass* m_pPass;   // the one looked at
		int m_sampler;                 // -1: none
		unsigned int m_threshold;      // the pixel constant that has it
		bool m_transformed;            // the texture's coordinates go through a matrix
	};

	// how a material looks, for the reflections: which of the parameters of its programs make its colour (-1: it has none)
	struct Look
	{
		const SlShaderPass* m_pPass;   // the one looked at
		int m_sampler;
		int m_colour;                  // the pixel constant it is times
		int m_vertexColour;            // the vertex constant it is times
		int m_tint;                    // the pixel constant whose first three numbers it is times, as far as the fourth says
		int m_brighter;                // the pixel constant that says how far the one below brightens it
		int m_brightness;
		int m_paint;                   // a car's colours, by the way it faces; m_sampler lies over them
		bool m_paintSphere;            // (SlRayInstance)
		bool m_byVertex;               // it is times the vertices' colour
		bool m_unlit;
	};

	struct Mesh
	{
		SlRayMesh* m_pMesh;            // 0: it can't be used
		const SlMeshCullTree* m_pSource;
		unsigned int m_frame;          // the display frame it last was in the scene
		double m_seconds;              // and when
		Holes m_holes;
		Look m_look;
		bool m_waves;
		bool m_cards;                  // (GetCards)
		int m_firstCaster;             // its instances that cast in this view (g_nextCaster), -1: none
		unsigned int m_view;           // the one that is about
	};
	typedef std::unordered_map<const void*, Mesh> Meshes;

	std::mutex g_mutex;
	Meshes g_still;   // by the SlMeshCullTree
	Meshes g_moving;  // by the vertex stream it is drawn from
	std::vector<SlRayInstance> g_instances;
	std::vector<int> g_nextCaster;  // of the same mesh, after each of them
	unsigned int g_kinds;           // SlRayKind: what is gone through
	unsigned int g_view;            // counts the views
	struct Place
	{
		float m_values[16];          // its transform and colour, or a lamp's
		double m_changed;            // when those last did
		double m_seconds;            // when it was last there
	};
	std::unordered_map<unsigned long long, Place> g_places;  // of each instance and lamp (Changes)
	const SlSceneEntity* g_entity;  // whose model is gone through

	// What an entity gave the rays when it was last gone through: most stay as they are, and going through them all takes long
	struct Kept
	{
		struct Seen
		{
			SlRayInstance m_instance;
			int m_caster;                // the one of m_casters it is the same as, -1: none
		};
		const SlModel* m_pModel;
		float m_matrix[16];
		int m_lod;
		unsigned int m_flags;
		unsigned int m_settings;     // what was gone through then
		unsigned int m_view;         // the last one it was in
		bool m_used;                 // that used this
		bool m_partly;               // something was left out, or belongs to another entity's: it can't be used
		bool m_moves;                // it has a skin
		double m_seconds;            // when it was gone through
		double m_changed;            // when it last was different from before
		unsigned int m_first;        // where m_casters begin among the view's
		std::vector<SlRayInstance> m_casters;
		std::vector<Seen> m_seen;
	};
	std::unordered_map<const SlSceneEntity*, Kept> g_kept;
	Kept* g_keeping;                // of g_entity
	struct Before
	{
		Kept* m_pKept;
		std::vector<SlRayInstance> m_casters;
		std::vector<Kept::Seen> m_seen;
	};
	std::vector<Before> g_before;   // what those gone through for this view gave before
	unsigned int g_beforeCount;
	std::vector<SlRayMesh*> g_replaced;  // meshes to release after this view, which g_kept may have
	unsigned int g_settings;
	double g_seconds;               // of this view
	std::vector<SlRayMove> g_moves;
	unsigned int g_newTriangles;

	// what draws the scene
	unsigned int g_sceneLayers;
	unsigned int g_scenePasses;
	unsigned int g_sceneMode;
	IDirect3DDevice9* g_pDevice;

	// the last view drawn
	unsigned int g_drawnFrame;
	unsigned int g_drawnWidth;
	unsigned int g_drawnHeight;
	SlSimdMath::SlVector4 g_drawnEye;
	SlSimdMath::SlMatrix4 g_frustum;  // the view's, for the one that is being gathered
	const SlTexture* g_drawnDepth;
	SlSimdMath::SlVector4 g_sun;      // the last lights drawn
	SlSimdMath::SlVector4 g_ambient;
	unsigned int g_lightLayers;       // what lights it
	unsigned int g_lightPasses;
	std::vector<SlRayLamp> g_lamps;
	std::vector<SlRayLamp> g_litLamps;  // those the last view is lit with

	// the reflections' textures, by the size of the views
	struct Targets
	{
		unsigned int m_width;
		unsigned int m_height;
		IDirect3DTexture9* m_pRays;
		IDirect3DTexture9* m_pPicture;
		IDirect3DTexture9* m_pShine;  // (SlRayTracedShine.h)
		unsigned int m_shineFrame;    // the display frame that was last drawn to in
		IDirect3DTexture9* m_pLamps;  // (this and the next are made when they are first drawn to)
		IDirect3DTexture9* m_pWater;
	};
	Targets g_targets[2];

	const unsigned int kBouncedProbes = SlRayBounced::kLevels * SlRayBounced::kProbes;
	const float kProbeSeconds[SlRayBounced::kLevels] = { 0.9f, 1.6f, 4.0f };  // each grid's probes are all traced again in that time
	const float kHurryProbeSeconds = 0.5f;  // and at first, while the light finds its way around
	const unsigned int kLookAgain[SlRayBounced::kLevels] = { 16, 10, 4 };  // which time those that no surface takes its light from are traced
	const double kHurrySeconds = 1.5;
	const unsigned int kMostProbes[SlRayBounced::kLevels] = { 700, 400, 400 };  // in one frame, of all the views (a slow frame doesn't make the next one slower)
	const unsigned int kMostNewProbes = 6000;  // with those just come into the grids
	const float kProbesSettle = 0.3f;       // seconds: how fast the light shown goes over to what was traced last

	// the probes of one view
	struct Grids
	{
		struct Probe
		{
			int m_cell[3];
			double m_time;                 // when it was last traced there, 0: not yet
			unsigned int m_turns;          // how often since then
		};
		const SlTexture* m_pPicture;     // the view's
		unsigned int m_frame;            // the display frame it was last drawn in
		unsigned int m_next[SlRayBounced::kLevels];  // the probe of each grid whose turn it is
		double m_begun;
		double m_time;
		float m_due[SlRayBounced::kLevels];          // probes, less than one
		std::vector<Probe> m_probes;
	};
	Grids g_grids[SlRayBounced::kViews];

	// the sky's light in a track's volumes, before what they are times
	struct Sky
	{
		const void* m_pTextures[3];
		float m_light[4][3];             // SlRayBounced::m_sky
	};
	Sky g_sky;

	const unsigned int kShadowPass = 10;
	const unsigned int kTextureMatrix = 126;  // the vertex constants of its two rows

	// calls use with each source of each instruction of a shader's code: the opcode, the register's type and its number
	template <typename Use> void ForEachSource(const std::vector<DWORD>& code, Use use)
	{
		for (size_t at = 1; at < code.size() && code[at] != D3DSIO_END;)
		{
			const DWORD opcode = code[at] & D3DSI_OPCODE_MASK;
			const unsigned int length = opcode == D3DSIO_COMMENT ? (code[at] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT :
				(code[at] & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
			for (unsigned int i = opcode == D3DSIO_TEXKILL ? 1 : 2; opcode != D3DSIO_COMMENT && opcode != D3DSIO_DCL && opcode != D3DSIO_DEF && i <= length && at + i < code.size(); ++i)
			{
				const DWORD token = code[at + i];
				use(opcode, (token & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT | (token & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2, token & D3DSP_REGNUM_MASK);
			}
			at += 1 + length;
		}
	}

	template <typename Shader> std::vector<DWORD> GetCode(Shader* shader)
	{
		UINT size = 0;
		if (shader == 0 || FAILED(shader->GetFunction(0, &size)))
		{
			return std::vector<DWORD>();
		}
		std::vector<DWORD> code(size / sizeof(DWORD));
		shader->GetFunction(code.data(), &size);
		return code;
	}

	const SlShaderPass* GetPass(const SlMaterial2* material, unsigned int pass)
	{
		const SlShader* const shader = material != 0 ? material->m_shader.Get() : 0;
		return shader != 0 && shader->m_entryCount > pass && shader->m_pEntries[pass].m_passCount != 0 ? &shader->m_pEntries[pass].m_pPasses[0] : 0;
	}

	// whether the program the material is drawn with waves its vertices about (flags, plants), away from the mesh as it is kept
	bool Waves(const SlMaterial2* material)
	{
		const SlShaderPass* const pass = GetPass(material, g_sceneMode);
		bool waves = false;
		if (pass != 0)
		{
			ForEachSource(GetCode(material->m_shader->m_pVertexPrograms[pass->m_vertexProgram].m_pVertexShader), [&](DWORD opcode, DWORD, DWORD)
			{
				waves = waves || opcode == D3DSIO_FRC || opcode == D3DSIO_SINCOS;
			});
		}
		return waves;
	}

	// the register of a program's parameter, from the table the compiler left in its code, -1 when it has none of that name
	int FindRegister(const std::vector<DWORD>& code, const char* name)
	{
		struct Constant
		{
			DWORD m_name;
			WORD m_set;
			WORD m_register;
			DWORD m_unused[3];
		};
		for (size_t at = 1; at + 5 < code.size() && (code[at] & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT; at += 1 + ((code[at] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT))
		{
			if (code[at + 1] != MAKEFOURCC('C', 'T', 'A', 'B'))
			{
				continue;
			}
			const char* const table = reinterpret_cast<const char*>(&code[at + 2]);
			const DWORD* const header = &code[at + 2];
			const Constant* const constants = reinterpret_cast<const Constant*>(table + header[4]);
			for (DWORD i = 0; i < header[3]; ++i)
			{
				if (strcmp(table + constants[i].m_name, name) == 0)
				{
					return constants[i].m_register;
				}
			}
		}
		return -1;
	}

	int FindFirstRegister(const std::vector<DWORD>& code, const char* const* names, unsigned int count)
	{
		int found = -1;
		for (unsigned int i = 0; i < count && found < 0; ++i)
		{
			found = FindRegister(code, names[i]);
		}
		return found;
	}

	Look FindLook(const SlMaterial2* material)
	{
		Look look = { GetPass(material, g_sceneMode), -1, -1, -1, -1, -1, -1, -1, false, false, false };
		if (look.m_pPass == 0)
		{
			return look;
		}
		const SlShader& shader = *material->m_shader.Get();
		const std::vector<DWORD> code = GetCode(shader.m_pPixelPrograms[look.m_pPass->m_pixelProgram].m_pPixelShader);
		const char* const textures[] = { "gAlbedoTexture", "gDiffuseTexture", "gEmissiveTexture", "gOverlay" };
		const char* const brighter[] = { "gInverseToneMappingBlend", "gToneReflParams" };
		look.m_sampler = FindFirstRegister(code, textures, 4);
		if (look.m_sampler < 0 || look.m_sampler == FindRegister(code, "gOverlay"))
		{
			look.m_paint = FindRegister(code, "gGradient");
			if (look.m_paint < 0)
			{
				look.m_paint = FindRegister(code, "gLitSphere");
				look.m_paintSphere = true;
			}
		}
		look.m_colour = FindRegister(code, "gDiffuseColour");
		look.m_vertexColour = FindRegister(GetCode(shader.m_pVertexPrograms[look.m_pPass->m_vertexProgram].m_pVertexShader), "gDiffuseColour");
		look.m_tint = FindRegister(code, "gAlbedoTint");
		look.m_brighter = FindFirstRegister(code, brighter, 2);
		look.m_brightness = FindRegister(code, "gITMGF");
		for (size_t at = 1; at + 2 < code.size() && code[at] != D3DSIO_END;)
		{
			const DWORD opcode = code[at] & D3DSI_OPCODE_MASK;
			const auto type = [](DWORD token) { return (token & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT | (token & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2; };
			look.m_byVertex = look.m_byVertex || (opcode == D3DSIO_DCL && type(code[at + 2]) == D3DSPR_INPUT && (code[at + 1] & D3DSP_DCL_USAGE_MASK) == D3DDECLUSAGE_COLOR);
			// (the G-buffer's second target is the colour that is lit)
			look.m_unlit = look.m_unlit || (opcode == D3DSIO_MOV && type(code[at + 1]) == D3DSPR_COLOROUT && (code[at + 1] & D3DSP_REGNUM_MASK) == 1 && type(code[at + 2]) == D3DSPR_CONST);
			at += 1 + (opcode == D3DSIO_COMMENT ? (code[at] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT : (code[at] & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT);
		}
		return look;
	}

	Holes FindHoles(const SlMaterial2* material)
	{
		Holes holes = { GetPass(material, kShadowPass), -1, 0, false };
		if (holes.m_pPass == 0)
		{
			return holes;
		}
		const SlShader& shader = *material->m_shader.Get();
		bool kills = false;
		int sampler = -1;
		ForEachSource(GetCode(shader.m_pPixelPrograms[holes.m_pPass->m_pixelProgram].m_pPixelShader), [&](DWORD opcode, DWORD type, DWORD number)
		{
			kills = kills || opcode == D3DSIO_TEXKILL;
			sampler = opcode == D3DSIO_TEX && type == D3DSPR_SAMPLER ? static_cast<int>(number) : sampler;
			holes.m_threshold = opcode == D3DSIO_ADD && type == D3DSPR_CONST ? number : holes.m_threshold;
		});
		ForEachSource(GetCode(shader.m_pVertexPrograms[holes.m_pPass->m_vertexProgram].m_pVertexShader), [&](DWORD, DWORD type, DWORD number)
		{
			holes.m_transformed = holes.m_transformed || (type == D3DSPR_CONST && number == kTextureMatrix);
		});
		holes.m_sampler = kills && sampler < 8 ? sampler : -1;
		return holes;
	}

	// a shader constant's four numbers as SlMaterial2_Platform::Set gives it to the device; 0 when nothing sets it
	const float* FindConstant(const SlRenderContext& context, const SlMaterial2& material, unsigned int slots, unsigned int number)
	{
		for (unsigned int slot = 0; slot < 8; ++slot)
		{
			const SlConstantBuffer* const buffer = context.m_boundBuffers[slot] != 0 ? context.m_boundBuffers[slot] : material.m_pConstantBuffers[slot];
			if ((slots & (1 << slot)) == 0 || buffer == 0 || buffer->m_pData == 0)
			{
				continue;
			}
			if (buffer->m_register >= 0)
			{
				const unsigned int first = static_cast<unsigned int>(buffer->m_register);
				if (number >= first && number < first + (buffer->m_size >> 4))
				{
					return buffer->m_pData + (number - first) * 4;
				}
				continue;
			}
			for (unsigned int i = 0; i < buffer->m_pRegisters->m_count; ++i)
			{
				const SlConstantRegisterRange& range = buffer->m_pRegisters->m_ranges[i];
				if (number >= range.m_register && number < range.m_register + range.m_count)
				{
					return buffer->m_pData + range.m_offset / sizeof(float) + (number - range.m_register) * 4;
				}
			}
		}
		return 0;
	}

	const SlSampler* GetSampler(const SlMaterial2& material, int sampler)
	{
		const SlSampler* const found = sampler >= 0 && sampler < 8 && material.m_samplers[sampler] != 0 ? material.m_samplers[sampler]->m_pOwner : 0;
		return found != 0 && found->m_texture.Get() != 0 ? found : 0;
	}

	void SetLook(const SlRenderContext& context, const SlMaterial2& material, const Look& look, SlRayInstance& instance)
	{
		const SlShader& shader = *material.m_shader.Get();
		const auto find = [&](int number, bool vertex)
		{
			return number < 0 ? static_cast<const float*>(0) : FindConstant(context, material, vertex ? shader.m_pVertexPrograms[look.m_pPass->m_vertexProgram].m_constantSlots :
				shader.m_pPixelPrograms[look.m_pPass->m_pixelProgram].m_constantSlots, static_cast<unsigned int>(number));
		};
		const SlSampler* const sampler = GetSampler(material, look.m_sampler);
		if (sampler != 0)
		{
			instance.m_pColour = sampler->m_texture->m_platform.m_p2D;
			instance.m_colourClamped = sampler->m_state.m_bits.m_addressU == SlTextureAddress_Clamp;
			instance.m_colourSrgb = sampler->m_state.m_bits.m_srgb != 0;
		}
		const SlSampler* const paint = GetSampler(material, look.m_paint);
		if (paint != 0)
		{
			instance.m_pPaint = paint->m_texture->m_platform.m_p2D;
			instance.m_paintSphere = look.m_paintSphere;
			instance.m_colourSrgb = paint->m_state.m_bits.m_srgb != 0;
		}
		const float* const colours[2] = { find(look.m_colour, false), find(look.m_vertexColour, true) };
		const float* const tint = find(look.m_tint, false);
		const float* const brighter = find(look.m_brighter, false);
		const float* const brightness = find(look.m_brightness, false);
		for (unsigned int i = 0; i < 3; ++i)
		{
			instance.m_colour[i] = (colours[0] != 0 ? colours[0][i] : 1.0f) * (colours[1] != 0 ? colours[1][i] : 1.0f) * (tint != 0 ? 1.0f + tint[3] * (tint[i] - 1.0f) : 1.0f) *
				(look.m_unlit && brighter != 0 && brightness != 0 ? 1.0f + brighter[0] * (brightness[0] - 1.0f) : 1.0f);
		}
		instance.m_unlit = look.m_unlit;
	}

	void SetHoles(const SlRenderContext& context, const SlMaterial2& material, const Holes& holes, SlRayInstance& instance)
	{
		const SlSampler* const sampler = GetSampler(material, holes.m_sampler);
		if (sampler == 0)
		{
			return;
		}
		const SlShader& shader = *material.m_shader.Get();
		const float* const threshold = FindConstant(context, material, shader.m_pPixelPrograms[holes.m_pPass->m_pixelProgram].m_constantSlots, holes.m_threshold);
		if (threshold == 0)
		{
			return;
		}
		instance.m_pTexture = sampler->m_texture->m_platform.m_p2D;
		instance.m_clamped = sampler->m_state.m_bits.m_addressU == SlTextureAddress_Clamp;
		instance.m_threshold = threshold[0];
	}

	void SetTextureMatrix(const SlRenderContext& context, const SlMaterial2& material, const SlShaderPass* pass, SlRayInstance& instance)
	{
		for (unsigned int row = 0; row < 2; ++row)
		{
			const float* const matrix = pass != 0 ? FindConstant(context, material, material.m_shader->m_pVertexPrograms[pass->m_vertexProgram].m_constantSlots, kTextureMatrix + row) : 0;
			float* const to = instance.m_texTransform + row * 3;
			to[0] = matrix != 0 ? matrix[0] : (row == 0 ? 1.0f : 0.0f);
			to[1] = matrix != 0 ? matrix[1] : (row == 1 ? 1.0f : 0.0f);
			to[2] = matrix != 0 ? matrix[3] : 0.0f;
		}
	}

	float FromHalf(unsigned short half)
	{
		const int exponent = half >> 10 & 31;
		const float value = exponent == 0 ? ldexpf(static_cast<float>(half & 1023), -24) : ldexpf(static_cast<float>(half & 1023 | 1024), exponent - 25);
		return (half & 0x8000) != 0 ? -value : value;
	}

	// up to four numbers of a vertex, as the programs get them
	void ReadElement(const SlVertexAttribute& element, const char* vertex, float to[4])
	{
		const void* const from = vertex + element.m_offset;
		for (unsigned int i = 0; i < element.m_count && i < 4; ++i)
		{
			switch (element.m_type)
			{
			case SlVertexElementType_Float: to[i] = static_cast<const float*>(from)[i]; break;
			case SlVertexElementType_Half: to[i] = FromHalf(static_cast<const unsigned short*>(from)[i]); break;
			case SlVertexElementType_ShortN: to[i] = static_cast<const short*>(from)[i] / 32767.0f; break;
			case SlVertexElementType_UByteN: to[i] = static_cast<const unsigned char*>(from)[i] / 255.0f; break;
			}
		}
	}

	unsigned int Pack(const float from[4], float one)
	{
		unsigned int packed = 0;
		for (unsigned int i = 0; i < 3; ++i)
		{
			const float value = from[i] < -1.0f ? -1.0f : (from[i] > 1.0f ? 1.0f : from[i]);
			packed |= (static_cast<unsigned int>(static_cast<int>(floorf(value * one + 0.5f))) & 0xFF) << (i * 8);
		}
		return packed;
	}

	// what the vertices are like (where they were made: a skin's normals don't turn with it)
	std::vector<SlRayVertex> GetVertices(const SlMeshCullTree& mesh, unsigned int count)
	{
		const SlVertexStream* const streams[3] = { mesh.m_pStream0, mesh.m_pFrameStream, mesh.m_pStream2 };
		const SlRayVertex empty = { { 0.0f, 0.0f }, 0, 0xFFFFFFFF };
		std::vector<SlRayVertex> vertices(count, empty);
		for (unsigned int i = 0; i < mesh.m_pDeclaration->m_numElements; ++i)
		{
			const SlVertexAttribute& element = mesh.m_pDeclaration->m_pElements[i];
			const SlVertexStream* const stream = element.m_stream < 3 ? streams[element.m_stream] : 0;
			if (element.m_usageIndex != 0 || stream == 0 || stream->m_platform.m_pInitialData == 0)
			{
				continue;
			}
			const char* vertex = static_cast<const char*>(stream->m_platform.m_pInitialData) + mesh.m_firstVertex * stream->m_stride;
			for (unsigned int v = 0; v < count; ++v, vertex += stream->m_stride)
			{
				float read[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				switch (element.m_usage)
				{
				case SlVertexElementUsage_TexCoord:
					ReadElement(element, vertex, read);
					vertices[v].m_texCoords[0] = read[0];
					vertices[v].m_texCoords[1] = read[1];
					break;
				case SlVertexElementUsage_Normal:
					ReadElement(element, vertex, read);
					vertices[v].m_normal = Pack(read, 127.0f);
					break;
				case SlVertexElementUsage_Colour:
					ReadElement(element, vertex, read);
					vertices[v].m_colour = Pack(read, 255.0f);
					break;
				}
			}
		}
		return vertices;
	}

	// How large the cards of a mesh are whose program turns them to whoever looks (leaves, rings of balls), times their corners; 0 for other
	// meshes. A card's vertices have its middle and their corner in two more texture coordinates.
	float GetCards(const SlRenderContext& context, const SlMaterial2& material)
	{
		const unsigned int modes[] = { kShadowPass, g_sceneMode };
		for (unsigned int mode : modes)
		{
			const SlShaderPass* const pass = GetPass(&material, mode);
			if (pass == 0)
			{
				continue;
			}
			const SlShaderProgram& program = material.m_shader->m_pVertexPrograms[pass->m_vertexProgram];
			const int number = FindRegister(GetCode(program.m_pVertexShader), "gFaceCamParams");
			const float* const size = number < 0 ? 0 : FindConstant(context, material, program.m_constantSlots, static_cast<unsigned int>(number));
			if (size != 0)
			{
				return size[0];
			}
		}
		return 0.0f;
	}

	// Cards as the rays meet them, who come from everywhere: each turned three ways about its middle, across one another.
	void CrossCards(const SlMeshCullTree& mesh, float size, SlRayMeshSource& source, std::vector<SlRayVertex>& looks, std::vector<float>& positions, std::vector<unsigned int>& indices)
	{
		const unsigned int count = source.m_vertexCount;
		const SlVertexStream* const streams[3] = { mesh.m_pStream0, mesh.m_pFrameStream, mesh.m_pStream2 };
		positions.assign(count * 9, 0.0f);
		for (unsigned int i = 0; i < mesh.m_pDeclaration->m_numElements; ++i)
		{
			const SlVertexAttribute& element = mesh.m_pDeclaration->m_pElements[i];
			const SlVertexStream* const stream = element.m_stream < 3 ? streams[element.m_stream] : 0;
			if (element.m_usage != SlVertexElementUsage_TexCoord || (element.m_usageIndex != 1 && element.m_usageIndex != 2) || stream == 0 || stream->m_platform.m_pInitialData == 0)
			{
				continue;
			}
			const char* vertex = static_cast<const char*>(stream->m_platform.m_pInitialData) + mesh.m_firstVertex * stream->m_stride;
			for (unsigned int v = 0; v < count; ++v, vertex += stream->m_stride)
			{
				float read[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				ReadElement(element, vertex, read);
				for (unsigned int turn = 0; turn < 3; ++turn)
				{
					float* const to = &positions[(turn * count + v) * 3];
					if (element.m_usageIndex == 1)
					{
						to[0] += read[0];
						to[1] += read[1];
						to[2] += read[2];
					}
					else
					{
						to[turn == 1 ? 2 : 0] += read[0] * size;
						to[turn == 2 ? 2 : 1] += read[1] * size;
					}
				}
			}
		}
		const size_t lookCount = looks.size();
		looks.resize(lookCount * 3);
		indices.resize(source.m_indexCount * 3);
		for (unsigned int turn = 0; turn < 3; ++turn)
		{
			std::copy(looks.begin(), looks.begin() + lookCount, looks.begin() + lookCount * turn);
			for (unsigned int i = 0; i < source.m_indexCount; ++i)
			{
				indices[turn * source.m_indexCount + i] = turn * count + (source.m_indexSize == 2 ? static_cast<const unsigned short*>(source.m_pIndices)[i] :
					static_cast<const unsigned int*>(source.m_pIndices)[i]);
			}
		}
		source.m_pPositions = positions.data();
		source.m_format = kSlRayPosition_Float3;
		source.m_stride = 3 * sizeof(float);
		source.m_vertexCount = count * 3;
		source.m_pIndices = indices.data();
		source.m_indexSize = 4;
		source.m_indexCount *= 3;
	}

	// how far the texture coordinates go over one unit of a mesh, on average
	float GetTexCoordsPerUnit(const SlVertexAttribute& element, const char* vertices, const SlRayMeshSource& source, const std::vector<SlRayVertex>& looks)
	{
		float area = 0.0f;
		float textureArea = 0.0f;
		for (unsigned int i = 0; i + 2 < source.m_indexCount; i += 3)
		{
			float at[3][4];
			const float* texCoords[3];
			for (unsigned int c = 0; c < 3; ++c)
			{
				const unsigned int index = source.m_indexSize == 4 ? static_cast<const unsigned int*>(source.m_pIndices)[i + c] : static_cast<const unsigned short*>(source.m_pIndices)[i + c];
				ReadElement(element, vertices + index * source.m_stride, at[c]);
				texCoords[c] = looks[index].m_texCoords;
			}
			const float a[3] = { at[1][0] - at[0][0], at[1][1] - at[0][1], at[1][2] - at[0][2] };
			const float b[3] = { at[2][0] - at[0][0], at[2][1] - at[0][1], at[2][2] - at[0][2] };
			const float across[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
			area += sqrtf(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
			textureArea += fabsf((texCoords[1][0] - texCoords[0][0]) * (texCoords[2][1] - texCoords[0][1]) - (texCoords[2][0] - texCoords[0][0]) * (texCoords[1][1] - texCoords[0][1]));
		}
		return area > 0.0f ? sqrtf(textureArea / area) : 0.0f;
	}

	SlRayMesh* CreateMesh(const SlMeshCullTree& mesh, bool moves, const Holes& holes, const Look& look, float cards)
	{
		const SlMeshCullNode& root = mesh.m_pNodes[0];
		const SlVertexStream* const stream = mesh.m_pStream0;
		const char* const positions = stream != 0 ? static_cast<const char*>(stream->m_platform.m_pInitialData) : 0;
		const char* const indices = static_cast<const char*>(mesh.m_pIndexStream->m_platform.m_pInitialData);
		const SlVertexDeclaration& declaration = *mesh.m_pDeclaration;
		for (unsigned int i = 0; i < declaration.m_numElements; ++i)
		{
			const SlVertexAttribute& element = declaration.m_pElements[i];
			if (element.m_usage != SlVertexElementUsage_Position || element.m_usageIndex != 0 || element.m_stream != 0)
			{
				continue;
			}
			const bool whole = element.m_type == SlVertexElementType_Float && element.m_count >= 3;
			if ((!whole && (element.m_type != SlVertexElementType_Half || element.m_count != 4)) || positions == 0 || indices == 0 || root.m_indexCount < 3)
			{
				return 0;
			}
			SlRayMeshSource source;
			source.m_pPositions = moves ? 0 : positions + mesh.m_firstVertex * stream->m_stride + element.m_offset;
			source.m_format = whole ? kSlRayPosition_Float3 : kSlRayPosition_Half4;
			source.m_offset = element.m_offset;
			source.m_stride = stream->m_stride;
			source.m_vertexCount = root.m_minVertex + root.m_numVertices;
			source.m_indexSize = mesh.m_pIndexStream->m_indexSize;
			source.m_pIndices = indices + (mesh.m_baseIndex + root.m_startIndex) * source.m_indexSize;
			source.m_indexCount = root.m_indexCount;
			std::vector<SlRayVertex> vertices;
			if (holes.m_sampler >= 0 || SlRayTracedLighting::s_reflections != 0 || SlRayTracedLighting::s_bounced != 0)
			{
				vertices = GetVertices(mesh, source.m_vertexCount);
				for (size_t v = 0; v < vertices.size() && !look.m_byVertex; ++v)
				{
					vertices[v].m_colour = 0xFFFFFFFF;
				}
			}
			std::vector<float> crossed;
			std::vector<unsigned int> crossedIndices;
			if (cards != 0.0f)
			{
				CrossCards(mesh, cards, source, vertices, crossed, crossedIndices);
			}
			source.m_pLook = vertices.empty() ? 0 : vertices.data();
			source.m_texCoordsPerUnit = cards == 0.0f && !vertices.empty() ? GetTexCoordsPerUnit(element, positions + mesh.m_firstVertex * stream->m_stride, source, vertices) : 0.0f;
			return SlRayTracing_CreateMesh(g_pDevice, source);
		}
		return 0;
	}

	double GetSeconds()
	{
		if (SlRayTracedLighting::s_testStep != 0.0f)
		{
			return SlDisplay::ms_uDisplayFrameID * static_cast<double>(SlRayTracedLighting::s_testStep);
		}
		LARGE_INTEGER now;
		LARGE_INTEGER frequency;
		QueryPerformanceCounter(&now);
		QueryPerformanceFrequency(&frequency);
		return static_cast<double>(now.QuadPart) / static_cast<double>(frequency.QuadPart);
	}

	// whether something's place or look is not what it was, or was not within two seconds
	bool Changes(unsigned long long key, const float* values, unsigned int count)
	{
		const auto added = g_places.insert(std::make_pair(key, Place()));
		Place& place = added.first->second;
		place.m_seconds = g_seconds;
		if (added.second || memcmp(place.m_values, values, count * sizeof(float)) != 0)
		{
			memcpy(place.m_values, values, count * sizeof(float));
			place.m_changed = added.second ? -1e9 : g_seconds;
		}
		return g_seconds - place.m_changed < 2.0;
	}

	// (a texture may go before its entity does)
	void Hold(const SlRayInstance& instance, bool hold)
	{
		for (IDirect3DTexture9* const texture : { instance.m_pTexture, instance.m_pColour, instance.m_pPaint })
		{
			if (texture != 0)
			{
				hold ? texture->AddRef() : texture->Release();
			}
		}
	}

	void Drop(std::vector<SlRayInstance>& casters, std::vector<Kept::Seen>& seen)
	{
		for (const SlRayInstance& instance : casters)
		{
			Hold(instance, false);
		}
		for (const Kept::Seen& each : seen)
		{
			Hold(each.m_instance, false);
		}
		casters.clear();
		seen.clear();
	}

	void DropKept()
	{
		for (auto& kept : g_kept)
		{
			Drop(kept.second.m_casters, kept.second.m_seen);
		}
		g_kept.clear();
	}

	bool IsSame(const SlRayInstance& a, const SlRayInstance& b)
	{
		return memcmp(a.m_transform, b.m_transform, sizeof(a.m_transform)) == 0 && memcmp(a.m_texTransform, b.m_texTransform, sizeof(a.m_texTransform)) == 0 &&
			memcmp(a.m_colour, b.m_colour, sizeof(a.m_colour)) == 0 && a.m_pTexture == b.m_pTexture && a.m_pColour == b.m_pColour && a.m_pPaint == b.m_pPaint &&
			a.m_threshold == b.m_threshold && a.m_kinds == b.m_kinds && a.m_unlit == b.m_unlit;
	}

	// (as SlSceneSphereTreeFactory::FrustumTest)
	bool IsInView(const SlCullSphere& sphere)
	{
		using namespace SlSimdMath;
		const SlVec at(sphere.m_sphere);
		const SlVec planes = SplatY(at) * g_frustum.row[1] + SplatX(at) * g_frustum.row[0] + (SplatZ(at) * g_frustum.row[2] + g_frustum.row[3]);
		return MoveMask(CmpLe(SlVec(0.0f, 0.0f, 0.0f, 0.0f), SplatW(at) + planes)) == 0xF;
	}

	// what the entity gave is used again for this view; else it is to be gone through (g_keeping)
	bool UseKept(const SlSceneModel& entity, const SlCullSphere& sphere, const SlModel* model)
	{
		Kept& kept = g_kept[&entity];
		g_keeping = &kept;
		if (kept.m_view == g_view)
		{
			return kept.m_used;
		}
		kept.m_view = g_view;
		kept.m_first = static_cast<unsigned int>(g_instances.size());
		const unsigned int flags = entity.m_passFlags * 31 + entity.m_layerMask;
		const bool same = kept.m_pModel == model && memcmp(kept.m_matrix, &entity.m_matrix, sizeof(kept.m_matrix)) == 0 && kept.m_lod == entity.m_lod &&
			kept.m_flags == flags && kept.m_settings == g_settings && !kept.m_partly;
		double lasts = g_seconds - kept.m_changed < kLiveSeconds ? 0.0 : kLookSeconds * (0.7 + (reinterpret_cast<uintptr_t>(&entity) >> 4) % 61 * 0.01);
		if (kept.m_moves)
		{
			const float* const place = kept.m_matrix + 12;
			const float x = place[0] - g_drawnEye[0], y = place[1] - g_drawnEye[1], z = place[2] - g_drawnEye[2];
			// (one in view for each: what is drawn would be behind its own older pose, and darken itself)
			lasts = IsInView(sphere) ? 0.0 : min(max(sqrtf(x * x + y * y + z * z) - 20.0f, 0.0f) * kPoseSecondsPerUnit, 0.5f);
		}
		kept.m_used = same && g_seconds - kept.m_seconds < lasts;
		if (!kept.m_used)
		{
			if (g_beforeCount == g_before.size())
			{
				g_before.push_back(Before());
			}
			Before& before = g_before[g_beforeCount++];
			before.m_pKept = &kept;
			before.m_casters.swap(kept.m_casters);
			before.m_seen.swap(kept.m_seen);
			kept.m_changed = same ? kept.m_changed : g_seconds;
			kept.m_pModel = model;
			memcpy(kept.m_matrix, &entity.m_matrix, sizeof(kept.m_matrix));
			kept.m_lod = entity.m_lod;
			kept.m_flags = flags;
			kept.m_settings = g_settings;
			kept.m_partly = false;
			kept.m_moves = false;
			kept.m_seconds = g_seconds;
		}
		return kept.m_used;
	}

	// those gone through for this view: whether they are what they were
	void CompareKept()
	{
		for (unsigned int i = 0; i < g_beforeCount; ++i)
		{
			Before& before = g_before[i];
			Kept& kept = *before.m_pKept;
			bool same = before.m_casters.size() == kept.m_casters.size() && before.m_seen.size() == kept.m_seen.size();
			for (size_t at = 0; same && at < kept.m_casters.size(); ++at)
			{
				same = IsSame(before.m_casters[at], kept.m_casters[at]);
			}
			for (size_t at = 0; same && at < kept.m_seen.size(); ++at)
			{
				same = IsSame(before.m_seen[at].m_instance, kept.m_seen[at].m_instance);
			}
			kept.m_changed = same ? kept.m_changed : g_seconds;
			Drop(before.m_casters, before.m_seen);
		}
		g_beforeCount = 0;
	}

	double g_tidied;                // when Tidy last did

	// what hasn't been there for a while goes
	void Tidy()
	{
		for (auto at = g_places.begin(); at != g_places.end();)
		{
			at = g_seconds - at->second.m_seconds > kKeptSeconds ? g_places.erase(at) : std::next(at);
		}
		for (Meshes::iterator at = g_moving.begin(); at != g_moving.end();)
		{
			if (g_seconds - at->second.m_seconds > kKeptSeconds)
			{
				SlRayTracing_ReleaseMesh(at->second.m_pMesh);
				at = g_moving.erase(at);
			}
			else
			{
				++at;
			}
		}
	}

	unsigned long long GetKey(const void* entity, const void* mesh, unsigned int number)
	{
		return (reinterpret_cast<uintptr_t>(entity) * 0x9E3779B97F4A7C15ull ^ reinterpret_cast<uintptr_t>(mesh)) * 0x9E3779B97F4A7C15ull + number;
	}

	SlRayLamp GetLamp(const SlSceneLight& entity)
	{
		using namespace SlSimdMath;
		const SlLight& light = *entity.m_light.Get();
		SlVector4 direction;
		Normalise3(SlVec(entity.m_matrix.row[2])).Store(direction);
		SlRayLamp lamp;
		for (unsigned int i = 0; i < 3; ++i)
		{
			lamp.m_position[i] = entity.m_matrix.row[3][i];
			lamp.m_direction[i] = direction[i];
			lamp.m_colour[i] = light.m_colour[i];
			lamp.m_fade[i] = light.m_params[i];
			lamp.m_cone[i] = light.m_params2[i];
		}
		lamp.m_still = 0;
		return lamp;
	}

	void AddLamp(const SlRenderContext& context, const SlSceneLight& entity)
	{
		using namespace SlSimdMath;
		const SlLight& light = *entity.m_light.Get();
		const SlVector4& eye = context.m_inverseView.row[3];
		const SlVector4& place = entity.m_matrix.row[3];
		const float x = place[0] - eye[0], y = place[1] - eye[1], z = place[2] - eye[2];
		if ((light.m_type != SlLightType_Point && light.m_type != SlLightType_Spot) || sqrtf(x * x + y * y + z * z) > light.m_params[0] + light.m_params[1] + kLampsReach)
		{
			return;
		}
		SlRayLamp lamp = GetLamp(entity);
		lamp.m_still = Changes(GetKey(&entity, 0, 0), lamp.m_position, 15) ? 0 : 1;
		g_lamps.push_back(lamp);
	}

	// every test passes: all is wanted, not what a camera or its place on the track shows
	void WantAll(SlRenderContext& context)
	{
		memset(&context.m_vpFrustum, 0, sizeof(context.m_vpFrustum));
		context.m_vpFrustum.row[3] = SlSimdMath::SlVector4(SlSimdMath::SlVec(1e9f, 1e9f, 1e9f, 1e9f));
	}

	// (an entity's own flags and matrix, as SlScenePSSMTask::ThreadProcess gives them to its model)
	struct Gather : public SlSceneSphereTreeCallback
	{
		SlRenderContext* m_pContext;
		unsigned int m_layers;
		unsigned int m_passes;
		unsigned int m_mode;
		bool m_lamps;  // those too

		virtual void RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere* sphere, SlSceneEntity* entity, SlSceneViewState)
		{
			if (m_lamps && (entity->m_passFlags & g_lightPasses) != 0 && (entity->m_layerMask & g_lightLayers) != 0 && entity->Is(SlSceneLight::ClassId()) != 0)
			{
				AddLamp(*m_pContext, *static_cast<const SlSceneLight*>(entity));
				return;
			}
			if ((entity->m_layerMask & m_layers) != m_layers || (entity->m_passFlags & m_passes) == 0 || entity->Is(SlSceneModel::ClassId()) == 0)
			{
				return;
			}
			SlSceneModel* const instance = static_cast<SlSceneModel*>(entity);
			const SlResPtr<SlModel> model = instance->GetModel();
			if (model.Get() == 0 || (model->m_pResource->m_passFlags & m_passes) == 0)
			{
				return;
			}
			SlModelInstanceData record;
			record.m_matrix = instance->m_matrix;
			record.m_cull = SlModelVisibility_Inside;
			record.m_mask = m_passes & instance->m_passFlags;
			record.m_selectorWord = instance->m_lod;
			g_entity = entity;
			const bool casts = (g_kinds & kSlRayKind_Sun) != 0;
			if (UseKept(*instance, *sphere, model.Get()))
			{
				const Kept& kept = *g_keeping;
				if (casts)
				{
					g_instances.insert(g_instances.end(), kept.m_casters.begin(), kept.m_casters.end());
					g_nextCaster.resize(g_instances.size(), -1);
				}
				for (size_t i = 0; !casts && i < kept.m_seen.size(); ++i)
				{
					const Kept::Seen& seen = kept.m_seen[i];
					if (seen.m_caster >= 0)
					{
						g_instances[kept.m_first + seen.m_caster] = seen.m_instance;
					}
					else
					{
						g_instances.push_back(seen.m_instance);
					}
				}
				return;
			}
			model->m_platform.RenderInstances(*m_pContext, 1, &record, m_mode);
		}
	};

	void Release(Targets& targets)
	{
		for (IDirect3DTexture9* const texture : { targets.m_pRays, targets.m_pPicture, targets.m_pShine, targets.m_pLamps, targets.m_pWater })
		{
			if (texture != 0)
			{
				texture->Release();
			}
		}
		targets = Targets();
	}

	// (0 when they can't be made)
	Targets* FindTargets(IDirect3DDevice9* device, unsigned int width, unsigned int height)
	{
		for (Targets& targets : g_targets)
		{
			if (targets.m_pShine != 0 && targets.m_width == width && targets.m_height == height)
			{
				return &targets;
			}
		}
		Release(g_targets[1]);
		g_targets[1] = g_targets[0];
		Targets& targets = g_targets[0];
		targets = Targets();
		targets.m_width = width;
		targets.m_height = height;
		if (device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &targets.m_pRays, 0) != D3D_OK ||
			device->CreateTexture((width + 1) / 2, (height + 1) / 2, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &targets.m_pPicture, 0) != D3D_OK ||
			device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A32B32G32R32F, D3DPOOL_DEFAULT, &targets.m_pShine, 0) != D3D_OK)
		{
			Release(targets);
			return 0;
		}
		return &targets;
	}
}

void SlRayTracedLighting::AddMesh(const SlRenderContext& context, const SlModelDrawState& state, const SlMeshCullTree& mesh)
{
	if ((g_kinds & kSlRayKind_Sun) == 0 && GetPass(state.m_pNextMaterial, state.m_pass) == 0)
	{
		return;
	}
	const bool moves = mesh.m_pMorphData != 0 || mesh.m_pSkinWeights != 0;
	SlVertexStream* const vertices = moves ? state.m_pDynamicBuffers[0] : 0;
	if (moves && vertices->m_platform.m_pVertexBuffer == 0)
	{
		return;
	}
	Meshes& meshes = moves ? g_moving : g_still;
	const void* const key = moves ? static_cast<const void*>(vertices) : &mesh;
	Meshes::iterator found = meshes.find(key);
	if (found != meshes.end() && found->second.m_pSource != &mesh)
	{
		g_replaced.push_back(found->second.m_pMesh);
		meshes.erase(found);
		found = meshes.end();
	}
	if (found == meshes.end())
	{
		if (g_newTriangles >= kMostNewTriangles)
		{
			g_keeping->m_partly = true;
			return;
		}
		g_newTriangles += mesh.m_pNodes[0].m_indexCount / 3;
		const Holes holes = FindHoles(state.m_pNextMaterial);
		const Look look = FindLook(state.m_pNextMaterial);
		const float cards = moves ? 0.0f : GetCards(context, *state.m_pNextMaterial);
		const Mesh made = { CreateMesh(mesh, moves, holes, look, cards), &mesh, SlDisplay::ms_uDisplayFrameID - 1, g_seconds, holes, look, Waves(state.m_pNextMaterial), cards != 0.0f, -1, 0 };
		found = meshes.insert(Meshes::value_type(key, made)).first;
	}
	Mesh& known = found->second;
	if (known.m_pMesh == 0)
	{
		++s_statLeftOut;
		return;
	}
	// (what waves would darken itself where it is drawn behind the one that is kept)
	const unsigned int still = g_kinds & (kSlRayKind_Still | kSlRayKind_StillSun);
	const unsigned int kinds = g_kinds & ~((known.m_waves ? kSlRayKind_Around : 0) | still);
	if (kinds == 0)
	{
		return;
	}
	if (moves && known.m_frame != SlDisplay::ms_uDisplayFrameID)
	{
		const SlRayMove move = { known.m_pMesh, vertices->m_platform.m_pVertexBuffer };
		g_moves.push_back(move);
	}
	known.m_frame = SlDisplay::ms_uDisplayFrameID;
	known.m_seconds = g_seconds;
	g_keeping->m_moves = g_keeping->m_moves || moves;
	if (known.m_view != g_view)
	{
		known.m_view = g_view;
		known.m_firstCaster = -1;
	}
	SlRayInstance instance = { known.m_pMesh };
	const SlMaterial2& material = *state.m_pNextMaterial;
	instance.m_twoSided = known.m_cards;
	const bool sameHoles = GetPass(&material, kShadowPass) == known.m_holes.m_pPass;
	if (sameHoles)
	{
		SetHoles(context, material, known.m_holes, instance);
	}
	const SlShaderPass* transform = sameHoles && known.m_holes.m_transformed ? known.m_holes.m_pPass : 0;
	if ((kinds & kSlRayKind_Mirror) != 0)
	{
		if (GetPass(&material, g_sceneMode) != known.m_look.m_pPass)
		{
			known.m_look = FindLook(&material);
		}
		SetLook(context, material, known.m_look, instance);
		transform = known.m_look.m_pPass;
	}
	SetTextureMatrix(context, material, transform, instance);
	for (unsigned int i = 0; i < state.m_currentCount; ++i)
	{
		if (state.m_pCurrent[i].m_visibility <= SlModelVisibility_Outside)
		{
			continue;
		}
		const SlSimdMath::SlVector4* const rows = state.m_pCurrent[i].m_nodeMatrix.row;
		for (unsigned int r = 0; r < 3; ++r)
		{
			for (unsigned int c = 0; c < 4; ++c)
			{
				instance.m_transform[r * 4 + c] = rows[c][r];
			}
		}
		instance.m_mirrored = rows[0][0] * (rows[1][1] * rows[2][2] - rows[1][2] * rows[2][1]) - rows[0][1] * (rows[1][0] * rows[2][2] - rows[1][2] * rows[2][0]) +
			rows[0][2] * (rows[1][0] * rows[2][1] - rows[1][1] * rows[2][0]) < 0.0f;
		float values[15];
		memcpy(values, instance.m_transform, sizeof(instance.m_transform));
		memcpy(values + 12, instance.m_colour, sizeof(instance.m_colour));
		instance.m_kinds = kinds | (still != 0 && !moves && !Changes(GetKey(g_entity, &mesh, i * 2 + (kinds & kSlRayKind_Sun)), values, 15) ? still : 0);
		if ((kinds & kSlRayKind_Sun) != 0)
		{
			g_nextCaster.push_back(known.m_firstCaster);
			known.m_firstCaster = static_cast<int>(g_instances.size());
			g_keeping->m_casters.push_back(instance);
			Hold(instance, true);
		}
		else
		{
			// (the same mesh in the same place once, for both)
			int caster = known.m_firstCaster;
			while (caster >= 0 && memcmp(g_instances[caster].m_transform, instance.m_transform, sizeof(instance.m_transform)) != 0)
			{
				caster = g_nextCaster[caster];
			}
			if (caster >= 0)
			{
				// (with how it looks)
				SlRayInstance& both = g_instances[caster];
				instance.m_kinds |= both.m_kinds;
				both = instance;
			}
			const int own = caster - static_cast<int>(g_keeping->m_first);
			g_keeping->m_partly = g_keeping->m_partly || (caster >= 0 && (own < 0 || own >= static_cast<int>(g_keeping->m_casters.size())));
			const Kept::Seen seen = { instance, caster >= 0 ? own : -1 };
			g_keeping->m_seen.push_back(seen);
			Hold(instance, true);
			if (caster >= 0)
			{
				continue;
			}
		}
		g_instances.push_back(instance);
	}
}

void SlRayTracedLighting::Forget(const SlMeshCullTree* meshes, unsigned int count)
{
	const std::lock_guard<std::mutex> lock(g_mutex);
	if (g_still.empty() && g_moving.empty())
	{
		return;
	}
	DropKept();
	for (unsigned int i = 0; i < count; ++i)
	{
		const Meshes::iterator found = g_still.find(&meshes[i]);
		if (found != g_still.end())
		{
			SlRayTracing_ReleaseMesh(found->second.m_pMesh);
			g_still.erase(found);
		}
	}
	for (Meshes::iterator at = g_moving.begin(); at != g_moving.end();)
	{
		if (at->second.m_pSource >= meshes && at->second.m_pSource < meshes + count)
		{
			SlRayTracing_ReleaseMesh(at->second.m_pMesh);
			at = g_moving.erase(at);
		}
		else
		{
			++at;
		}
	}
}

void SlRayTracedLighting::BeginScene(SlRenderContext& context, const SlSceneGBufferTask& task)
{
	if (s_reflections < 2 || !SlRayTracing_IsAvailable() || context.m_deviceLost != 0 || task.m_buffer0.Get() == 0 || task.m_buffer3.Get() != 0)
	{
		return;
	}
	Targets* const targets = FindTargets(context.m_pDevice, task.m_buffer0->m_width, task.m_buffer0->m_height);
	IDirect3DSurface9* surface = 0;
	if (targets != 0 && targets->m_pShine->GetSurfaceLevel(0, &surface) == D3D_OK)
	{
		context.m_pDevice->ColorFill(surface, 0, 0);
		context.m_pDevice->SetRenderTarget(3, surface);
		surface->Release();
		targets->m_shineFrame = SlDisplay::ms_uDisplayFrameID;
	}
}

void SlRayTracedLighting::SetScene(const SlSceneGBufferTask& task)
{
	g_sceneLayers = task.m_sceneCamera.Get()->m_gatherMask;
	g_scenePasses = task.m_modelMask;
	g_sceneMode = task.m_renderMode;
}

void SlRayTracedLighting::SetLights(const SlSceneTask& task, const SlSimdMath::SlVector4& ambient, const SlSimdMath::SlVector4& sun)
{
	g_lightLayers = task.m_sceneCamera.Get()->m_gatherMask;
	g_lightPasses = task.m_modelMask;
	g_ambient = ambient;
	g_sun = sun;
}

bool SlRayTracedLighting::Draw(SlRenderContext& context, SlSceneManager* manager, const SlScenePSSMMaskTask& task)
{
	const bool looks = s_reflections != 0 || s_bounced != 0;  // how the meshes look matters
	const bool around = s_occlusion != 0 || s_shadows == 3;   // (what the lamps light is what is drawn, and so is what is in their way)
	if ((s_shadows == 0 && s_occlusion == 0 && !looks) || !SlRayTracing_IsAvailable())
	{
		return false;
	}
	const std::lock_guard<std::mutex> lock(g_mutex);
	const SlScenePSSMTask& shadows = *task.m_shadowTask.Get();
	const SlSceneCamera& view = *task.m_sceneCamera.Get();
	g_instances.clear();
	g_nextCaster.clear();
	++g_view;
	g_moves.clear();
	g_newTriangles = 0;
	g_pDevice = context.m_pDevice;
	s_statLeftOut = 0;
	const int volume = context.m_pvsVolume;
	context.m_pvsVolume = -1;
	s_gathering = true;
	Gather gather;
	gather.m_pContext = &context;
	gather.m_layers = shadows.m_sceneCamera->m_gatherMask;
	gather.m_passes = shadows.m_modelMask;
	gather.m_mode = kShadowPass;
	gather.m_lamps = false;
	g_lamps.clear();
	g_seconds = GetSeconds();
	g_settings = (looks ? 1 : 0) | (around ? 2 : 0) | (s_bounced != 0 ? 4 : 0) | (s_shadows != 0 ? 8 : 0) |
		((gather.m_layers * 31 + gather.m_passes) * 31 + (g_sceneLayers * 31 + g_scenePasses) * 31 + g_sceneMode) << 4;
	g_kinds = kSlRayKind_Sun | (s_bounced != 0 ? kSlRayKind_StillSun : 0);
	const SlSimdMath::SlVector4 centre(SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f));
	SlModelLibrary::SetViewMatrix(context, view.m_viewMatrix);
	view.m_pCamera->Set(context);
	g_frustum = context.m_vpFrustum;
	if ((s_shadows != 0 || looks) && gather.m_layers != 0)
	{
		// (the models' levels of detail are the shadow maps', for the size the light sees them in)
		SlModelLibrary::SetViewMatrix(context, shadows.m_splitViews[0]);
		SlModelLibrary::SetProjectionMatrix(context, shadows.m_splitProjections[0]);
		WantAll(context);
		manager->m_pSphereTreeFactory->RangeTest(centre, 1e9f, &gather);
	}
	SlModelLibrary::SetViewMatrix(context, view.m_viewMatrix);
	view.m_pCamera->Set(context);
	if ((around || looks) && g_sceneLayers != 0)
	{
		const SlSimdMath::SlMatrix4 frustum = context.m_vpFrustum;
		WantAll(context);
		gather.m_layers = g_sceneLayers;
		gather.m_passes = g_scenePasses;
		gather.m_mode = g_sceneMode;
		gather.m_lamps = looks;
		g_kinds = (around ? kSlRayKind_Around : 0) | (looks ? kSlRayKind_Mirror : 0) | (s_bounced != 0 ? kSlRayKind_Still : 0);
		manager->m_pSphereTreeFactory->RangeTest(centre, 1e9f, &gather);
		context.m_vpFrustum = frustum;
	}
	CompareKept();
	if (g_seconds - g_tidied > 1.0 || g_seconds < g_tidied)
	{
		g_tidied = g_seconds;
		for (auto at = g_kept.begin(); at != g_kept.end();)
		{
			if (g_seconds - at->second.m_seconds > kKeptSeconds)
			{
				Drop(at->second.m_casters, at->second.m_seen);
				at = g_kept.erase(at);
			}
			else
			{
				++at;
			}
		}
		Tidy();
	}
	s_gathering = false;
	context.m_pvsVolume = volume;

	if (g_instances.empty())
	{
		return false;
	}

	SlRayView rays;
	rays.m_pDepth = task.m_depth->m_platform.m_p2D;
	rays.m_pNormals = task.m_normals->m_platform.m_p2D;
	rays.m_pMask = s_shadows != 0 ? task.m_renderTarget.m_colour[0].m_texture->m_platform.m_p2D : 0;
	rays.m_width = task.m_viewport.m_width;
	rays.m_height = task.m_viewport.m_height;
	const SlSimdMath::SlMatrix4& camera = context.m_inverseView;
	const SlSimdMath::SlMatrix4& projection = context.m_projection;  // (with the upscaler's jitter)
	const float x = 1.0f / projection.row[0][0];
	const float y = 1.0f / projection.row[1][1];
	for (unsigned int i = 0; i < 3; ++i)
	{
		rays.m_eye[i] = camera.row[3][i];
		rays.m_right[i] = camera.row[0][i] * x;
		rays.m_up[i] = camera.row[1][i] * y;
		rays.m_forward[i] = camera.row[0][i] * projection.row[2][0] * x + camera.row[1][i] * projection.row[2][1] * y - camera.row[2][i];
		rays.m_light[i] = shadows.m_lightMatrix.row[2][i];
	}
	rays.m_softness = s_shadows == 1 ? 0.0f : kSunRadius;
	const float nearest = view.m_pCamera->m_near;
	const float farthest = view.m_pCamera->m_far;
	rays.m_depthScale[0] = farthest / (farthest - nearest);
	rays.m_depthScale[1] = -nearest * farthest / (farthest - nearest);
	rays.m_pInstances = &g_instances[0];
	rays.m_instanceCount = static_cast<unsigned int>(g_instances.size());
	rays.m_pMoves = g_moves.empty() ? 0 : &g_moves[0];
	rays.m_moveCount = static_cast<unsigned int>(g_moves.size());
	const bool drawn = SlRayTracing_DrawView(context.m_pDevice, rays);
	if (!g_replaced.empty())
	{
		DropKept();
		for (SlRayMesh*& mesh : g_replaced)
		{
			SlRayTracing_ReleaseMesh(mesh);
		}
		g_replaced.clear();
	}
	if (!drawn)
	{
		return false;
	}
	++s_statDrawn;
	g_drawnFrame = SlDisplay::ms_uDisplayFrameID;
	g_drawnWidth = rays.m_width;
	g_drawnHeight = rays.m_height;
	g_drawnEye = camera.row[3];
	g_drawnDepth = task.m_depth.Get();
	return s_shadows != 0;
}

namespace
{
	// the last view drawn is the one of this size and place
	bool IsDrawn(const SlRenderContext& context, const SlTexture& picture)
	{
		const SlSimdMath::SlVector4& eye = context.m_inverseView.row[3];
		return SlRayTracing_IsAvailable() && g_drawnFrame == SlDisplay::ms_uDisplayFrameID && g_drawnWidth == picture.m_width &&
			g_drawnHeight == picture.m_height && eye[0] == g_drawnEye[0] && eye[1] == g_drawnEye[1] && eye[2] == g_drawnEye[2];
	}

	// what lights the scene (bounced: the task that has the track's volumes, 0: without)
	SlRayLights GetLights(const SlSceneDeferredGIShadingTask* bounced)
	{
		SlRayLights lights = { };
		const bool withBounced = bounced != 0 && bounced->m_giEnabled != 0 && bounced->m_giTexture0.Get() != 0 && bounced->m_giTexture1.Get() != 0 && bounced->m_giTexture2.Get() != 0;
		if (withBounced)
		{
			lights.m_pBounced[0] = bounced->m_giTexture0->m_platform.m_pTexture;
			lights.m_pBounced[1] = bounced->m_giTexture1->m_platform.m_pTexture;
			lights.m_pBounced[2] = bounced->m_giTexture2->m_platform.m_pTexture;
		}
		lights.m_pLamps = g_lamps.data();
		lights.m_lampCount = static_cast<unsigned int>(g_lamps.size());
		lights.m_lampShadows = SlRayTracedLighting::s_shadows == 3;
		for (unsigned int i = 0; i < 3; ++i)
		{
			lights.m_sun[i] = g_sun[i];
			lights.m_ambient[i] = g_ambient[i];
			lights.m_bounced[i] = withBounced ? bounced->m_vectorA[i] : 0.0f;
			lights.m_bouncedFrom[i] = withBounced ? bounced->m_box.m_min[i] : 0.0f;
			lights.m_bouncedTo[i] = withBounced ? bounced->m_box.m_max[i] : 1.0f;
		}
		return lights;
	}

	// The volumes have, for each colour, the light on a surface: the fourth number, less the first three of the volumes along y, z and x times
	// its normal. Of their highest layer's cells, without those inside something (dark), the mean is the sky's, as it comes from each direction.
	void FindSky(IDirect3DBaseTexture9* const (&textures)[3])
	{
		if (memcmp(g_sky.m_pTextures, textures, sizeof(textures)) == 0)
		{
			return;
		}
		memset(&g_sky, 0, sizeof(g_sky));
		memcpy(g_sky.m_pTextures, textures, sizeof(textures));
		D3DVOLUME_DESC size;
		D3DLOCKED_BOX boxes[3];
		unsigned int locked = 0;
		for (; locked < 3; ++locked)
		{
			IDirect3DVolumeTexture9* const volume = textures[locked] != 0 && textures[locked]->GetType() == D3DRTYPE_VOLUMETEXTURE ? static_cast<IDirect3DVolumeTexture9*>(textures[locked]) : 0;
			if (volume == 0 || volume->GetLevelDesc(0, &size) != D3D_OK || size.Format != D3DFMT_A16B16G16R16F || volume->LockBox(0, &boxes[locked], 0, D3DLOCK_READONLY) != D3D_OK)
			{
				break;
			}
		}
		unsigned int count = 0;
		for (unsigned int z = 0; locked == 3 && z < size.Depth; ++z)
		{
			for (unsigned int x = 0; x < size.Width; ++x)
			{
				float cell[3][4];
				for (unsigned int i = 0; i < 12; ++i)
				{
					const D3DLOCKED_BOX& box = boxes[i / 4];
					const char* const row = static_cast<const char*>(box.pBits) + z * box.SlicePitch + (size.Height - 1) * box.RowPitch;
					cell[i / 4][i % 4] = FromHalf(reinterpret_cast<const unsigned short*>(row)[x * 4 + i % 4]);
				}
				if (cell[0][3] + cell[1][3] + cell[2][3] < 0.01f)
				{
					continue;
				}
				++count;
				for (unsigned int i = 0; i < 3; ++i)
				{
					g_sky.m_light[0][i] += cell[i][3];
					g_sky.m_light[1][i] -= cell[2][i] * 1.5f;
					g_sky.m_light[2][i] -= cell[0][i] * 1.5f;
					g_sky.m_light[3][i] -= cell[1][i] * 1.5f;
				}
			}
		}
		for (unsigned int i = 0; i < 12 && count != 0; ++i)
		{
			g_sky.m_light[i / 3][i % 3] /= static_cast<float>(count);
		}
		while (locked != 0)
		{
			static_cast<IDirect3DVolumeTexture9*>(textures[--locked])->UnlockBox(0);
		}
	}

	// the view's probes, those drawn least recently when it has none
	Grids& FindGrids(const SlTexture* picture)
	{
		Grids* oldest = &g_grids[0];
		for (Grids& grids : g_grids)
		{
			if (grids.m_pPicture == picture)
			{
				return grids;
			}
			oldest = static_cast<int>(grids.m_frame - oldest->m_frame) < 0 ? &grids : oldest;
		}
		*oldest = Grids();
		oldest->m_pPicture = picture;
		return *oldest;
	}

	// where the grids are around the eye, and which of their probes are traced for this picture
	void ChooseProbes(Grids& grids, SlRayBounced& bounced, std::vector<SlRayProbe>& chosen)
	{
		const int sizes[3] = { SlRayBounced::kAcross, SlRayBounced::kHigh, SlRayBounced::kAcross };
		const double now = GetSeconds();
		// (after a while without it, another race maybe, it is as if it was never there)
		bounced.m_empty = grids.m_probes.empty() || SlDisplay::ms_uDisplayFrameID - grids.m_frame > 2 || now < grids.m_time;
		if (bounced.m_empty)
		{
			grids.m_probes.assign(kBouncedProbes, Grids::Probe());
			grids.m_time = now;
			grids.m_begun = now;
			memset(grids.m_due, 0, sizeof(grids.m_due));
		}
		const float passed = static_cast<float>(now - grids.m_time);
		const bool hurries = now - grids.m_begun < kHurrySeconds;
		bounced.m_settle = 1.0f - expf(static_cast<float>(grids.m_time - now) / kProbesSettle);
		grids.m_time = now;
		grids.m_frame = SlDisplay::ms_uDisplayFrameID;
		unsigned int views = 0;
		for (const Grids& other : g_grids)
		{
			views += other.m_pPicture != 0 && SlDisplay::ms_uDisplayFrameID - other.m_frame < 2 ? 1 : 0;
		}
		const auto trace = [&](unsigned int index)
		{
			Grids::Probe& probe = grids.m_probes[index];
			// (what no surface takes its light from, every 15 seconds or so: something may have come near)
			probe.m_turns = probe.m_time == 0.0 ? 0 : probe.m_turns + 1;
			const SlRayProbe traced = { index, static_cast<unsigned int>(probe.m_time == 0.0 ? SlRayProbe::kHow_Fresh : ((probe.m_turns + index) % kLookAgain[index / SlRayBounced::kProbes] == 0 ? SlRayProbe::kHow_Always : SlRayProbe::kHow_IfNear)) };
			chosen.push_back(traced);
			probe.m_time = now;
		};
		for (unsigned int level = 0; level < SlRayBounced::kLevels; ++level)
		{
			int* const corner = bounced.m_corners[level];
			for (unsigned int i = 0; i < 3; ++i)
			{
				corner[i] = static_cast<int>(floorf(g_drawnEye[i] / g_SlRayTracing_probeSpacing[level] + 0.5f)) - sizes[i] / 2;
			}
			for (int z = 0; z < sizes[2]; ++z)
			{
				for (int y = 0; y < sizes[1]; ++y)
				{
					for (int x = 0; x < sizes[0]; ++x)
					{
						const int cell[3] = { corner[0] + x, corner[1] + y, corner[2] + z };
						unsigned int place[3];
						for (unsigned int i = 0; i < 3; ++i)
						{
							place[i] = static_cast<unsigned int>((cell[i] % sizes[i] + sizes[i]) % sizes[i]);
						}
						const unsigned int index = ((level * sizes[2] + place[2]) * sizes[1] + place[1]) * sizes[0] + place[0];
						Grids::Probe& probe = grids.m_probes[index];
						if (probe.m_time == 0.0 || memcmp(probe.m_cell, cell, sizeof(cell)) != 0)
						{
							memcpy(probe.m_cell, cell, sizeof(cell));
							probe.m_time = 0.0;
							if (chosen.size() < kMostNewProbes / views)
							{
								trace(index);
							}
						}
					}
				}
			}
		}
		for (unsigned int level = 0; level < SlRayBounced::kLevels; ++level)
		{
			grids.m_due[level] += passed * SlRayBounced::kProbes / (hurries ? kHurryProbeSeconds : kProbeSeconds[level]);
			unsigned int due = static_cast<unsigned int>(grids.m_due[level]);
			grids.m_due[level] -= static_cast<float>(due);
			for (due = min(due, kMostProbes[level] / views); due != 0 && chosen.size() < kMostNewProbes / views; --due)
			{
				const unsigned int index = level * SlRayBounced::kProbes + grids.m_next[level];
				if (grids.m_probes[index].m_time != now)
				{
					trace(index);
				}
				grids.m_next[level] = (grids.m_next[level] + 1) % SlRayBounced::kProbes;
			}
		}
	}

}

bool SlRayTracedLighting::BeginLamps(SlRenderContext& context, const SlSceneDeferredShadingTask& task)
{
	g_litLamps.clear();
	const SlTexture* const picture = task.m_renderTarget.m_colour[0].m_texture.Get();
	if (s_shadows != 3 || !SlRayTracing_IsAvailable() || g_drawnFrame != SlDisplay::ms_uDisplayFrameID || g_drawnDepth != task.m_renderTarget.m_depth.Get() ||
		picture == 0 || task.m_point.Get() == 0 || GetSampler(*task.m_point.Get(), 1) == 0)
	{
		return false;
	}
	Targets* const targets = FindTargets(context.m_pDevice, picture->m_width, picture->m_height);
	IDirect3DSurface9* surface = 0;
	if (targets == 0 || (targets->m_pLamps == 0 && context.m_pDevice->CreateTexture(picture->m_width, picture->m_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F,
		D3DPOOL_DEFAULT, &targets->m_pLamps, 0) != D3D_OK) || targets->m_pLamps->GetSurfaceLevel(0, &surface) != D3D_OK)
	{
		return false;
	}
	context.m_pDevice->ColorFill(surface, 0, 0);
	context.m_pDevice->SetRenderTarget(0, surface);
	surface->Release();
	return true;
}

void SlRayTracedLighting::AddLitLamp(const SlSceneLight& light)
{
	g_litLamps.push_back(GetLamp(light));
}

void SlRayTracedLighting::DrawLamps(SlRenderContext& context, const SlSceneDeferredShadingTask& task)
{
	const SlTexture& picture = *task.m_renderTarget.m_colour[0].m_texture.Get();
	IDirect3DSurface9* surface = 0;
	if (picture.m_platform.m_p2D->GetSurfaceLevel(0, &surface) == D3D_OK)
	{
		context.m_pDevice->SetRenderTarget(0, surface);
		surface->Release();
	}
	SlRayLampLight light = { picture.m_platform.m_p2D, GetSampler(*task.m_point.Get(), 1)->m_texture->m_platform.m_p2D,
		FindTargets(context.m_pDevice, picture.m_width, picture.m_height)->m_pLamps };
	light.m_lights.m_pLamps = g_litLamps.data();
	light.m_lights.m_lampCount = static_cast<unsigned int>(g_litLamps.size());
	light.m_lights.m_bouncedTo[0] = light.m_lights.m_bouncedTo[1] = light.m_lights.m_bouncedTo[2] = 1.0f;
	SlRayTracing_DrawLamps(context.m_pDevice, light);
	s_statLamps = light.m_lights.m_lampCount;
}

bool SlRayTracedLighting::DrawOcclusion(SlRenderContext& context, const SlTexture& normals, const SlTexture& target)
{
	if (s_occlusion == 0 || !IsDrawn(context, target))
	{
		return false;
	}
	const SlRayOcclusion occlusion = { normals.m_platform.m_p2D, target.m_platform.m_p2D, kOcclusionRadius, s_occlusion };
	return SlRayTracing_DrawOcclusion(context.m_pDevice, occlusion);
}

IDirect3DTexture9* SlRayTracedLighting::GetRays(SlRenderContext& context, const SlTexture& scene)
{
	if ((s_reflections == 0 && s_shadows == 0) || !IsDrawn(context, scene))
	{
		return 0;
	}
	const Targets* const targets = FindTargets(context.m_pDevice, scene.m_width, scene.m_height);
	return targets != 0 ? targets->m_pRays : 0;
}

IDirect3DTexture9* SlRayTracedLighting::DrawWater(SlRenderContext& context, const SlTexture& scene, bool first)
{
	Targets* const targets = FindTargets(context.m_pDevice, scene.m_width, scene.m_height);
	if (s_shadows == 0 || targets == 0 || (targets->m_pWater == 0 && context.m_pDevice->CreateTexture(scene.m_width, scene.m_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R16F,
		D3DPOOL_DEFAULT, &targets->m_pWater, 0) != D3D_OK))
	{
		return 0;
	}
	IDirect3DSurface9* surface = 0;
	if (first && targets->m_pWater->GetSurfaceLevel(0, &surface) == D3D_OK)
	{
		context.m_pDevice->ColorFill(surface, 0, 0xFFFFFFFF);
		surface->Release();
	}
	return SlRayTracing_DrawWater(context.m_pDevice, targets->m_pRays, targets->m_pWater) ? targets->m_pWater : 0;
}

IDirect3DTexture9* SlRayTracedLighting::GetWaterShadows(SlRenderContext& context, const SlTexture& scene)
{
	const Targets* const targets = IsDrawn(context, scene) ? FindTargets(context.m_pDevice, scene.m_width, scene.m_height) : 0;
	return targets != 0 ? targets->m_pWater : 0;
}

IDirect3DTexture9* SlRayTracedLighting::DrawReflections(SlRenderContext& context, const SlTexture& scene, const SlSceneDeferredGIShadingTask* bounced)
{
	const Targets* const targets = FindTargets(context.m_pDevice, scene.m_width, scene.m_height);
	if (targets == 0)
	{
		return 0;
	}
	const SlRayReflections reflections = { targets->m_pRays, scene.m_platform.m_p2D, targets->m_pPicture, GetLights(bounced) };
	return SlRayTracing_DrawReflections(context.m_pDevice, reflections) ? targets->m_pPicture : 0;
}

bool SlRayTracedLighting::DrawBounced(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task)
{
	const SlTexture* const picture = task.m_renderTarget.m_colour[0].m_texture.Get();
	if (s_bounced == 0 || !SlRayTracing_IsAvailable() || g_drawnFrame != SlDisplay::ms_uDisplayFrameID || g_drawnDepth != task.m_renderTarget.m_depth.Get() || task.m_material.Get() == 0)
	{
		return false;
	}
	const SlSampler* const colour = GetSampler(*task.m_material.Get(), 4);
	const SlSampler* const normals = GetSampler(*task.m_material.Get(), 5);
	if (picture == 0 || colour == 0 || normals == 0)
	{
		return false;
	}
	SlRayBounced bounced = { picture->m_platform.m_p2D, normals->m_texture->m_platform.m_p2D, colour->m_texture->m_platform.m_p2D };
	bounced.m_lights = GetLights(&task);
	FindSky(bounced.m_lights.m_pBounced);
	for (unsigned int i = 0; i < 4; ++i)
	{
		for (unsigned int c = 0; c < 3; ++c)
		{
			bounced.m_sky[i][c] = g_sky.m_light[i][c] * bounced.m_lights.m_bounced[c];
		}
		// (only a track's volumes set the task's: in the main menu they are whatever was in memory)
		bounced.m_diffuse[i] = task.m_giEnabled != 0 ? task.m_vectorA[i] : 1.0f;
		bounced.m_specular[i] = task.m_giEnabled != 0 ? task.m_vectorB[i] : 1.0f;
	}
	Grids& grids = FindGrids(picture);
	std::vector<SlRayProbe> probes;
	ChooseProbes(grids, bounced, probes);
	bounced.m_quality = s_bounced;
	bounced.m_view = static_cast<unsigned int>(&grids - g_grids);
	bounced.m_pProbes = probes.data();
	bounced.m_probeCount = static_cast<unsigned int>(probes.size());
	return SlRayTracing_DrawBounced(context.m_pDevice, bounced);
}

void SlRayTracedLighting::DrawShine(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task)
{
	const SlTexture* const picture = task.m_renderTarget.m_colour[0].m_texture.Get();
	if (s_reflections < 2 || !SlRayTracing_IsAvailable() || picture == 0 || g_drawnFrame != SlDisplay::ms_uDisplayFrameID || g_drawnDepth != task.m_renderTarget.m_depth.Get())
	{
		return;
	}
	const Targets* const targets = FindTargets(context.m_pDevice, picture->m_width, picture->m_height);
	if (targets != 0 && targets->m_shineFrame == SlDisplay::ms_uDisplayFrameID)
	{
		const SlRayShine shine = { targets->m_pShine, picture->m_platform.m_p2D, GetLights(&task) };
		SlRayTracing_DrawShine(context.m_pDevice, shine);
	}
}

void SlRayTracedLighting::ReleaseRenderTargetsForResize()
{
	const std::lock_guard<std::mutex> lock(g_mutex);
	DropKept();
	Release(g_targets[0]);
	Release(g_targets[1]);
}

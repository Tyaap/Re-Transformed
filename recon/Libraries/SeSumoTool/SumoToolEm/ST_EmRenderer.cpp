#include "ST_EmRenderer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SiffRenderer.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffChunkHandler.h"
#include "Libraries/Race/Source/SiffLoaderClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SiffRendererEmMaterialData.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GroupObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CScissorObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SePrimManager.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "ST_EmTexture.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffFont.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CStringGenerator.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/FontManager.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextObject.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <xmmintrin.h>
#include <map>
#include <float.h>

namespace
{
	const double kPositionScale = 1000.0;
}

// a counter nothing in the PC build uses
SlInterlockedS32 g_unknown00EC1F54;  // 0x00EC1F54
SlColour<0, 1, 2, 3> g_SiffRendererEm_TextColour;  // 0x00EECB64 (RenderKeyframeText's finalColour)

// The quad's corner texture coordinates ((0,0), (1,0), (1,1), (0,1), as 16-byte vectors).
__m128 g_SiffRendererEm_QuadCorners[4] =
{
	_mm_setr_ps(0.0f, 0.0f, 0.0f, 0.0f),
	_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f),
	_mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f),
	_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)
};  // 0x00EC1F70

__declspec(align(16)) struct SiffRenderQuad
{
	SiffRenderQuad() : m_pScissor(0), m_pKeyFrames(0), m_pTexture(0)
	{
	}

	float m_u[4]; // +0x00
	float m_v[4]; // +0x10
	float m_originX; // +0x20
	float m_originY; // +0x24
	int m_style; // +0x28
	float m_depth; // +0x2C
	const CScissorObject* m_pScissor; // +0x30
	const CKeyFrameEntry* m_pKeyFrames; // +0x34 its width and height size the quad
	const ST_EmTextureEntry* m_pTexture; // +0x38 none for plain colour
	SlColour<0, 1, 2, 3> m_colours[4]; // +0x3C
};

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

// Beginning a frame only records its number; the bool argument is not used.
void SiffRenderer::BeginFrame(unsigned int frame, bool)
{
	g_scene_manager.m_currentListId = frame;
}

// The tool renderer's start (from EmSumoToolManager::OnPostManagersInitialised): the renderer the
// tool manager holds takes the default depth of each of its 15 material slots (four 0,
// four -1, four -0.01, three -0.5), then sets its materials up.
void SiffRendererEm_Initialise()
{
	SiffRendererEm* const renderer = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	for (int i = 0; i < 4; ++i)
	{
		renderer->m_styleDepths[i] = 0.0f;
	}
	renderer->m_styleDepths[7] = -1.0f;
	renderer->m_styleDepths[6] = -1.0f;
	renderer->m_styleDepths[5] = -1.0f;
	renderer->m_styleDepths[4] = -1.0f;
	renderer->m_styleDepths[11] = -0.01f;
	renderer->m_styleDepths[10] = -0.01f;
	renderer->m_styleDepths[9] = -0.01f;
	renderer->m_styleDepths[8] = -0.01f;
	renderer->m_styleDepths[14] = -0.5f;
	renderer->m_styleDepths[12] = -0.5f;
	renderer->m_styleDepths[13] = -0.5f;
	renderer->Initialise_Materials();
}

// the custom texture chunks' handler goes with the renderer ("PTEX" in the file's byte order)
SiffRendererEm::~SiffRendererEm()
{
	const std::map<unsigned int, SiffChunkHandler*>::iterator handler = g_siff_loader.find(0x58455450);
	if (handler != g_siff_loader.end())
	{
		delete handler->second;
		g_siff_loader.erase(handler);
	}
}

SiffRendererEm::SiffRendererEm()
{
	m_unknown40 = 1.0f;
	SlSimdMath::StoreIdentity(m_transform);
}

// The renderer's materials made on the render thread (queued by Initialise_Materials): for each kind (0 = Gouraud with
// the PosCol declaration and sesimple.material, 1 = textured with PosColTex and sesimpletex.material) the 15 slots get
// the base material instanced with their states. Slots 0-3 blend without depth (0, 1 additive, 2 with blend op 1, 3
// opaque), 4-11 test and write depth (6/10 blended, 7/11 opaque, 4/8 depth only, 5/9 depth only with alpha test for the
// textured kind), 12-14 blend with the depth test greater-equal and no depth writes. The renderer comes as a copy of
// its pointer in the task's data.
void SiffRendererEm::InitMaterials_OnCreateRuntimeMaterialTask_AllInOneGo_OnePrimType(SlRenderContext& context, int kind, unsigned int materialHash,
	SlVertexDeclaration* declaration, void* data)
{
	SiffRendererEm* const renderer = *static_cast<SiffRendererEm* const*>(data);
	SiffRendererEmMaterialData material;
	material.m_materialHash = materialHash;
	material.m_pVertexDeclaration = declaration;
	material.m_reservedNode = 0;
	material.m_srcBlend = SlBlendFactor_SrcAlpha;
	material.m_destBlend = SlBlendFactor_InvSrcAlpha;
	material.m_blendOp = SlBlendOp_Add;
	material.m_depthFunc = SlCompareFunc_Always;
	material.m_depthWriteEnable = 0;
	material.m_alphaFunc = SlCompareFunc_GreaterEqual;
	material.m_alphaTestEnable = 0;
	material.m_blendEnable = 1;
	material.m_depthEnable = 0;
	material.m_colourWriteMask = 0xF;
	material.m_node = renderer->m_materials[0][kind];
	material.CreateMaterial(context);
	material.m_destBlend = SlBlendFactor_One;
	material.m_node = renderer->m_materials[1][kind];
	material.CreateMaterial(context);
	material.m_blendOp = SlBlendOp_Subtract;
	material.m_node = renderer->m_materials[2][kind];
	material.CreateMaterial(context);
	material.m_blendOp = SlBlendOp_Add;
	material.m_destBlend = SlBlendFactor_InvSrcAlpha;
	material.m_blendEnable = 0;
	material.m_node = renderer->m_materials[3][kind];
	material.CreateMaterial(context);
	material.m_depthEnable = 1;
	material.m_depthWriteEnable = 1;
	material.m_alphaTestEnable = 0;
	material.m_blendEnable = 1;
	material.m_node = renderer->m_materials[6][kind];
	material.CreateMaterial(context);
	material.m_node = renderer->m_materials[10][kind];
	material.CreateMaterial(context);
	material.m_blendEnable = 0;
	material.m_node = renderer->m_materials[7][kind];
	material.CreateMaterial(context);
	material.m_node = renderer->m_materials[11][kind];
	material.CreateMaterial(context);
	material.m_colourWriteMask = 0;
	material.m_node = renderer->m_materials[4][kind];
	material.CreateMaterial(context);
	material.m_node = renderer->m_materials[8][kind];
	material.CreateMaterial(context);
	if (kind != 0)
	{
		material.m_alphaTestEnable = 1;
	}
	material.m_node = renderer->m_materials[5][kind];
	material.CreateMaterial(context);
	material.m_node = renderer->m_materials[9][kind];
	material.CreateMaterial(context);
	material.m_materialHash = materialHash;
	material.m_alphaTestEnable = 0;
	material.m_depthWriteEnable = 0;
	material.m_depthFunc = SlCompareFunc_GreaterEqual;
	material.m_blendEnable = 1;
	material.m_colourWriteMask = 0xF;
	material.m_node = renderer->m_materials[12][kind];
	material.CreateMaterial(context);
	material.m_destBlend = SlBlendFactor_One;
	material.m_node = renderer->m_materials[13][kind];
	material.CreateMaterial(context);
	material.m_blendOp = SlBlendOp_Subtract;
	material.m_node = renderer->m_materials[14][kind];
	material.CreateMaterial(context);
}

// The 15 pairs of named material nodes; the render thread makes their materials
// (InitMaterials_OnCreateRuntimeMaterialTask_AllInOnceGo, which gets a copy of the renderer pointer).
void SiffRendererEm::InitMaterials_OnCreateRuntimeMaterialTask_AllInOnceGo(SlRenderContext& context, void* data)
{
	InitMaterials_OnCreateRuntimeMaterialTask_AllInOneGo_OnePrimType(context, 0, SlStringIdHash<18>::Calc("sesimple.material", kFnvOffsetBasis),
		SlRuntimePrim::ms_pvtxDeclaration_PosCol.Get(), data);
	InitMaterials_OnCreateRuntimeMaterialTask_AllInOneGo_OnePrimType(context, 1, SlStringIdHash<21>::Calc("sesimpletex.material", kFnvOffsetBasis),
		SlRuntimePrim::ms_pvtxDeclaration_PosColTex.Get(), data);
}

// One material of the renderer: the base material (by name hash) instanced, bound to the setup's
// vertex declaration with its shader and given to the node; its first pass gets the setup's blend,
// depth and alpha test states (alpha reference 100, the alpha blend one/one/add, culling off) and
// its first sampler clamps in U, V and W (address mode 2).
void SiffRendererEmMaterialData::CreateMaterial(SlRenderContext& context) const
{
	SlSamplerState sampler;
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetMaxAnisotropy(0);

	SlRenderState state;
	SlRenderStateBits& values = state.m_bits;
	values.m_blendEnable = m_blendEnable;
	values.m_alphaTestEnable = m_alphaTestEnable;
	values.m_alphaRef = 100;
	values.m_alphaFunc = m_alphaFunc;
	values.m_depthEnable = m_depthEnable;
	values.m_depthWriteEnable = m_depthWriteEnable;
	values.m_depthFunc = m_depthFunc;
	values.m_srcBlend = m_srcBlend;
	values.m_destBlend = m_destBlend;
	values.m_blendOp = m_blendOp;
	values.m_srcBlendAlpha = SlBlendFactor_One;
	values.m_destBlendAlpha = SlBlendFactor_One;
	values.m_blendOpAlpha = SlBlendOp_Add;
	values.m_colourWriteMask = m_colourWriteMask;
	values.m_cullEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendSeparate | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable |
		SlRenderStateMask0_CullEnable | SlRenderStateMask0_AlphaTestEnable;
	state.m_masks[1] = SlRenderStateMask1_AlphaRef | SlRenderStateMask1_AlphaFunc | SlRenderStateMask1_DepthFunc | SlRenderStateMask1_ColourWriteMask;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	SlRenderStateBits& values2 = state.m_bits2;
	values2.m_blendEnable = 0;
	values2.m_alphaTestEnable = 0;
	values2.m_alphaRef = 0;
	values2.m_alphaFunc = 0;
	values2.m_depthEnable = 0;
	values2.m_depthWriteEnable = 0;
	values2.m_depthFunc = 0;
	values2.m_srcBlend = 0;
	values2.m_destBlend = 0;
	values2.m_blendOp = 0;
	values2.m_srcBlendAlpha = 0;
	values2.m_destBlendAlpha = 0;
	values2.m_blendOpAlpha = 0;
	values2.m_colourWriteMask = 0;
	values2.m_cullEnable = 0;

	const SlResPtr<SlMaterial2> found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(m_materialHash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	const SlResPtr<SlMaterial2> material = SlMaterial2_Allocate();
	material->Instance(context, found);
	{
		const SlResPtr<SlMaterialBinding> binding = SlMaterialBinding_Create();
		binding->Create(context, material->GetShader(context), SlResPtr<SlVertexDeclaration>(m_pVertexDeclaration));
		material->m_binding = binding;
	}
	m_node->SetMaterial(material);
	if (material->m_stateCount != 0)
	{
		material->m_pStates->Set(state);
	}
	WaterUtils_ApplySampler(material->m_samplers[0], sampler);
}

// what the quads' runtime primitive does when it is drawn: the first sampler of the material gets
// the texture given as the callback's data, or none when the primitive has finished
void SiffRendererEm_SetQuadTexture(const SlPrimitiveCreationParams* params, SlRenderContext& context, bool finished)
{
	if (finished)
	{
		const SlResPtr<SlTexture> none;
		SlSampler* const sampler = params->m_material->m_samplers[0];
		if (sampler != 0)
		{
			sampler->SetTexture(context, none);
		}
	}
	else
	{
		const SlResPtr<SlTexture> texture(static_cast<SlTexture*>(params->m_callbackData));
		SlSampler* const sampler = params->m_material->m_samplers[0];
		if (sampler != 0)
		{
			sampler->SetTexture(context, texture);
		}
	}
}

void SiffRendererEm::Initialise_Materials()
{
	SlStringT<char> name;
	for (int i = 0; i < 15; ++i)
	{
		name.Sprintf("SumoTool_Material_Gouraud_%d", i);
		m_materials[i][0] = SeCreateNode<SeDefinitionMaterialNode>();
		m_materials[i][0]->SetUidName(name.AsChar(), 1);
		name.Sprintf("SumoTool_Material_Textured_%d", i);
		m_materials[i][1] = SeCreateNode<SeDefinitionMaterialNode>();
		m_materials[i][1]->SetUidName(name.AsChar(), 1);
	}
	SiffRendererEm* self = this;
	SlRenderer::QueueFunctionTask(&InitMaterials_OnCreateRuntimeMaterialTask_AllInOnceGo, &self, sizeof(self));
}

namespace
{
	// Not in the original: how a quad is drawn beside the 16:9 area (SiffRendererEm_FitQuad)
	struct QuadFade
	{
		bool m_hidden;
		bool m_graded;           // the corners' positions decide the alpha over the quad
		bool m_upright;
		bool m_axes[2];          // the axes the area ends on before the screen does
		float m_alpha;
		float m_corners[4][2];   // in parts of the area
	};

	const unsigned int kFadeCells = 12;  // a graded quad's cells along each axis

	// (not in the original) where a graded quad's cells end along it (0..1), for its ends' places along the axis (in parts
	// of the area): an upright one's where the fade begins and ends, the rest of the cells empty; else evenly
	void FadeLines(float (&lines)[kFadeCells + 1], bool upright, float from, float to)
	{
		for (unsigned int i = 0; i <= kFadeCells; ++i)
		{
			lines[i] = static_cast<float>(i) / kFadeCells;
		}
		if (!upright || from == to)
		{
			return;
		}
		const float places[4] = { -SiffScreenFit::kBesideNone, -SiffScreenFit::kBesideWhole, 1.0f + SiffScreenFit::kBesideWhole, 1.0f + SiffScreenFit::kBesideNone };
		unsigned int count = 1;
		for (int i = 0; i < 4; ++i)
		{
			const float line = (places[from < to ? i : 3 - i] - from) / (to - from);
			if (line > 0.0f && line < 1.0f)
			{
				lines[count++] = line;
			}
		}
		while (count <= kFadeCells)
		{
			lines[count++] = 1.0f;
		}
	}

	// (not in the original) whether the object or a group around it is drawn beside the area
	bool ShownBesideArea(const CObjectEntry* object)
	{
		for (; object != 0; object = object->m_pParentObject)
		{
			if (object->m_besideArea)
			{
				return true;
			}
		}
		return false;
	}

	// (not in the original) where the object, or the nearest group around it that has a place, belongs in a view taller than the
	// area; what follows the 3D view has its place from the view's middle
	SiffScreenFit::Anchor AnchorOf(const CObjectEntry* object)
	{
		for (; object != 0; object = object->m_pParentObject)
		{
			if (object->m_besideArea)
			{
				return SiffScreenFit::kAnchor_Middle;
			}
			if (object->m_anchor != SiffScreenFit::kAnchor_Middle)
			{
				return static_cast<SiffScreenFit::Anchor>(object->m_anchor);
			}
		}
		return SiffScreenFit::kAnchor_Middle;
	}

	// (not in the original) the colour with its alpha scaled
	unsigned int ScaleAlpha(unsigned int colour, float scale)
	{
		return scale >= 1.0f ? colour : (colour & 0x00FFFFFF) | static_cast<unsigned int>(static_cast<float>(colour >> 24) * scale + 0.5f) << 24;
	}
}

// Not in the original: the fit of what is drawn now: a split screen view's window is drawn with its HUD from its corner
SiffScreenFit::Fit SiffScreenFit::ForDrawnWindow(const CObjectEntry* object)
{
	const SeWindowNode* const window = SeWindowManager::ms_pActiveWindow;
	Fit fit = window == 0 || window->m_rect.m_width <= 0.0f || window->m_rect.m_height <= 0.0f ? Current() :
		ForView(window->m_rect.m_width / 1000.0f, window->m_rect.m_height / 1000.0f);
	Place(&fit.m_y, AnchorOf(object));
	return fit;
}

// Not in the original: a quad's corners from the 16:9 area to the screen (SiffScreenFit.h). A quad that covers the area
// from edge to edge is made to reach the screen's edges: a background, a shade, a fade or a bar across the screen. A
// picture of the whole area's size grows in both directions, so that it keeps its shape. A plain band across the area that
// touches an edge with its long side (the menus' shades, a bar sliding in) reaches the screen's edge there too. What else
// is drawn beside the area is faded out, unless the object is for the whole screen.
static QuadFade SiffRendererEm_FitQuad(float (&corners)[4][2], const SiffRenderQuad& quad, const CObjectEntry& object)
{
	QuadFade fade;
	fade.m_hidden = false;
	fade.m_graded = false;
	fade.m_alpha = 1.0f;
	SiffScreenFit::Fit fit = SiffScreenFit::ForDrawnWindow(&object);
	if (fit.None())
	{
		return fade;
	}
	const float kEdge = 0.002f;
	const bool upright = fabsf(corners[0][0] - corners[3][0]) < kEdge && fabsf(corners[1][0] - corners[2][0]) < kEdge &&
		fabsf(corners[0][1] - corners[1][1]) < kEdge && fabsf(corners[2][1] - corners[3][1]) < kEdge;
	fade.m_upright = upright;
	// (the quad worked on in parts of the area, 0..1: a split screen view's is half the size)
	const float sizes[2] = { fit.m_x.m_size, fit.m_y.m_size };
	// (the area's share of the view along the axis where it is the smaller one)
	const float shareX = fit.m_x.m_share * (fit.m_x.m_size / fit.m_x.m_view);
	const float shareY = fit.m_y.m_share * (fit.m_y.m_size / fit.m_y.m_view);
	const float smaller = shareX < shareY ? shareX : shareY;
	float low[2];
	float high[2];
	bool across[2];
	for (int axis = 0; axis < 2; ++axis)
	{
		low[axis] = corners[0][axis] / sizes[axis];
		high[axis] = low[axis];
		for (int corner = 0; corner < 4; ++corner)
		{
			const float value = corners[corner][axis] / sizes[axis];
			fade.m_corners[corner][axis] = value;
			low[axis] = value < low[axis] ? value : low[axis];
			high[axis] = value > high[axis] ? value : high[axis];
		}
		across[axis] = upright && low[axis] <= kEdge && high[axis] >= 1.0f - kEdge;
	}
	// (a picture of the area's size off it along one axis is one of a row that scrolls over the screen, the transitions'
	// clouds, or slides in: it grows about the area's middle as one on the area does, so that they still meet, cover the
	// screen, and are off it when they are off the area)
	const bool picture = quad.m_pTexture != 0 && upright && (across[0] || across[1]) &&
		high[0] - low[0] >= 1.0f - 2.0f * kEdge && high[1] - low[1] >= 1.0f - 2.0f * kEdge;
	const bool anywhere = ShownBesideArea(&object);
	if (picture)
	{
		SiffScreenFit::Place(&fit.m_y, SiffScreenFit::kAnchor_Middle);
	}
	const SiffScreenFit::Axis axes[2] = {
		{ fit.m_x.m_share, 1.0f, fit.m_x.m_view / sizes[0], fit.m_x.m_shift / sizes[0] },
		{ fit.m_y.m_share, 1.0f, fit.m_y.m_view / sizes[1], fit.m_y.m_shift / sizes[1] } };
	for (int axis = 0; axis < 2; ++axis)
	{
		const float first = SiffScreenFit::First(axes[axis]);
		const float last = SiffScreenFit::Last(axes[axis]);
		const float size = high[axis] - low[axis];
		float newLow = low[axis];
		float newHigh = high[axis];
		fade.m_axes[axis] = false;
		if (picture)
		{
			newLow = (newLow - 0.5f) / smaller + 0.5f;
			newHigh = (newHigh - 0.5f) / smaller + 0.5f;
		}
		else if (across[axis])
		{
			newLow = newLow < first ? newLow : first;
			newHigh = newHigh > last ? newHigh : last;
		}
		else if (!axes[axis].None() && !anywhere)
		{
			const bool band = quad.m_pTexture == 0 && across[1 - axis] && size > 0.0f;
			if (high[axis] <= 0.0f || low[axis] >= 1.0f)
			{
				fade.m_hidden = true;
				return fade;
			}
			if (band && low[axis] <= kEdge)
			{
				// (sliding out, it is all off the screen when it is all off the area)
				newHigh += low[axis] < 0.0f ? first * (-low[axis] / size) : 0.0f;
				newLow = newLow < first ? newLow : first;
			}
			else if (band && high[axis] >= 1.0f - kEdge)
			{
				newLow += high[axis] > 1.0f ? (last - 1.0f) * ((high[axis] - 1.0f) / size) : 0.0f;
				newHigh = newHigh > last ? newHigh : last;
			}
			else
			{
				fade.m_axes[axis] = true;
				fade.m_alpha *= SiffScreenFit::InsideShare(low[axis], high[axis]);
				fade.m_graded = fade.m_graded || SiffScreenFit::BesideFade(low[axis]) < 1.0f || SiffScreenFit::BesideFade(high[axis]) < 1.0f;
			}
		}
		const bool moved = newLow != low[axis] || newHigh != high[axis];
		const float middle = (low[axis] + high[axis]) * 0.5f;
		for (int corner = 0; corner < 4; ++corner)
		{
			const float from = fade.m_corners[corner][axis];
			const float value = moved ? (from < middle ? newLow : newHigh) : from;
			corners[corner][axis] = SiffScreenFit::ToScreen(value, axes[axis]) * sizes[axis];
		}
	}
	return fade;
}

// Not in the original: one corner value of a graded quad between its corners' values
static float SiffRendererEm_Between(const float (&values)[4], float across, float down)
{
	const float top = values[0] + (values[1] - values[0]) * across;
	const float bottom = values[3] + (values[2] - values[3]) * across;
	return top + (bottom - top) * down;
}

// Not in the original: a quad that reaches out of the 16:9 area, its alpha going down with the distance from it: drawn as
// a grid of cells over the corners (on the screen, with their colours, and their texture coordinates where it has any)
template <class Vertex>
static void SiffRendererEm_FillGraded(Vertex* vertices, unsigned int* indices, unsigned int base, const QuadFade& fade,
	const float (&corners)[4][2], const unsigned int (&colours)[4], float depth, void (*texture)(Vertex&, const float (&)[4][2], float, float),
	const float (&coords)[4][2])
{
	const unsigned int kRow = kFadeCells + 1;
	float columns[kRow];
	float rows[kRow];
	FadeLines(columns, fade.m_upright, fade.m_corners[0][0], fade.m_corners[1][0]);
	FadeLines(rows, fade.m_upright, fade.m_corners[0][1], fade.m_corners[3][1]);
	for (unsigned int row = 0; row < kRow; ++row)
	{
		for (unsigned int column = 0; column < kRow; ++column)
		{
			const float across = columns[column];
			const float down = rows[row];
			Vertex& vertex = vertices[row * kRow + column];
			float alpha = fade.m_alpha;
			for (int axis = 0; axis < 2; ++axis)
			{
				const float screen[4] = { corners[0][axis], corners[1][axis], corners[2][axis], corners[3][axis] };
				vertex.m_position[axis] = static_cast<float>(SiffRendererEm_Between(screen, across, down) * kPositionScale);
				if (fade.m_axes[axis])
				{
					const float area[4] = { fade.m_corners[0][axis], fade.m_corners[1][axis], fade.m_corners[2][axis], fade.m_corners[3][axis] };
					alpha *= SiffScreenFit::BesideFade(SiffRendererEm_Between(area, across, down));
				}
			}
			vertex.m_position[2] = depth;
			unsigned int colour = 0;
			for (int shift = 0; shift < 32; shift += 8)
			{
				float part[4];
				for (int corner = 0; corner < 4; ++corner)
				{
					part[corner] = static_cast<float>(colours[corner] >> shift & 0xFF);
				}
				colour |= static_cast<unsigned int>(SiffRendererEm_Between(part, across, down) + 0.5f) << shift;
			}
			vertex.m_colour = ScaleAlpha(colour, alpha);
			if (texture != 0)
			{
				texture(vertex, coords, across, down);
			}
		}
	}
	for (unsigned int row = 0; row < kFadeCells; ++row)
	{
		for (unsigned int column = 0; column < kFadeCells; ++column)
		{
			const unsigned int corner = base + row * kRow + column;
			const unsigned int cell[6] = { corner, corner + 1, corner + kRow + 1, corner, corner + kRow + 1, corner + kRow };
			for (int i = 0; i < 6; ++i)
			{
				*indices++ = cell[i];
			}
		}
	}
}

static void SiffRendererEm_GradedTexture(SlPrimVertex_PosColTex& vertex, const float (&coords)[4][2], float across, float down)
{
	for (int axis = 0; axis < 2; ++axis)
	{
		const float values[4] = { coords[0][axis], coords[1][axis], coords[2][axis], coords[3][axis] };
		vertex.m_texCoord[axis] = SiffRendererEm_Between(values, across, down);
	}
}

// Drawing an object's quad. The texture and Gouraud objects fill a quad from their data and state; its
// corners go through the object's transform and, with a scissor, are clamped to the scissor's rectangle,
// the texture coordinates and corner colours following them. Positions are drawn in thousandths.
void SiffRendererEm_RenderQuad(SiffRendererEm* renderer, const CObjectEntry& object, const SiffRenderQuad& quad)
{
	const float* const m = object.m_transform.m_matrix;
	const float left = -quad.m_originX;
	const float top = -quad.m_originY;
	const float right = quad.m_pKeyFrames->m_width - quad.m_originX;
	const float bottom = quad.m_pKeyFrames->m_height - quad.m_originY;
	float corners[4][2] =
	{
		{ left * m[0] + top * m[1] + m[2], left * m[3] + top * m[4] + m[5] },
		{ right * m[0] + top * m[1] + m[2], right * m[3] + top * m[4] + m[5] },
		{ right * m[0] + bottom * m[1] + m[2], right * m[3] + bottom * m[4] + m[5] },
		{ left * m[0] + bottom * m[1] + m[2], left * m[3] + bottom * m[4] + m[5] }
	};
	if (quad.m_pScissor != 0)
	{
		g_SiffRendererEm_QuadCorners[0] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.0f);
		g_SiffRendererEm_QuadCorners[1] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
		g_SiffRendererEm_QuadCorners[2] = _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f);
		g_SiffRendererEm_QuadCorners[3] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
		const float perWidth = 1.0f / (corners[1][0] - corners[0][0]);
		const float perHeight = 1.0f / (corners[3][1] - corners[0][1]);
		for (int corner = 3; corner >= 0; --corner)
		{
			const float x = corners[corner][0] < quad.m_pScissor->m_clipLeft ? quad.m_pScissor->m_clipLeft
				: (corners[corner][0] > quad.m_pScissor->m_clipRight ? quad.m_pScissor->m_clipRight : corners[corner][0]);
			const float y = corners[corner][1] < quad.m_pScissor->m_clipTop ? quad.m_pScissor->m_clipTop
				: (corners[corner][1] > quad.m_pScissor->m_clipBottom ? quad.m_pScissor->m_clipBottom : corners[corner][1]);
			if (corners[corner][0] != x || corners[corner][1] != y)
			{
				g_SiffRendererEm_QuadCorners[corner].m128_f32[0] = (x - corners[0][0]) * perWidth;
				g_SiffRendererEm_QuadCorners[corner].m128_f32[1] = (y - corners[0][1]) * perHeight;
				corners[corner][0] = x;
				corners[corner][1] = y;
			}
		}
	}
	// not in the original: the corners to the screen, and the quad's fade beside the 16:9 area
	const QuadFade fade = SiffRendererEm_FitQuad(corners, quad, object);
	if (fade.m_hidden)
	{
		return;
	}
	const unsigned int indexCount = fade.m_graded ? kFadeCells * kFadeCells * 6 : 6;
	const unsigned int vertexCount = fade.m_graded ? (kFadeCells + 1) * (kFadeCells + 1) : 4;
	unsigned int colours[4];
	float coords[4][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } };
	if (quad.m_pTexture == 0)
	{
		static SlPrimPacket_PosCol s_packet;
		SeDefinitionMaterialNode* const material = quad.m_style != 0 ? renderer->m_materials[quad.m_style][0].Get() : SeMaterialManager::m_pDebug_PosColMaterialDef.Get();
		if (SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColBuffer(material, SlPrimitiveType_TriangleList, indexCount, vertexCount, s_packet, 1, 0, 0) == 0 || s_packet.m_pVertices == 0)
		{
			return;
		}
		for (int corner = 0; corner < 4; ++corner)
		{
			if (quad.m_pScissor != 0)
			{
				SlColourRGBA top = quad.m_colours[0];
				SlColourRGBA bottom = quad.m_colours[1];
				SlColour_Lerp(top.m_v, quad.m_colours[3].m_v, g_SiffRendererEm_QuadCorners[corner].m128_f32[1]);
				SlColour_Lerp(bottom.m_v, quad.m_colours[2].m_v, g_SiffRendererEm_QuadCorners[corner].m128_f32[1]);
				SlColour_Lerp(top.m_v, bottom.m_v, g_SiffRendererEm_QuadCorners[corner].m128_f32[0]);
				colours[corner] = top.m_packed;
			}
			else
			{
				colours[corner] = quad.m_colours[corner].m_packed;
			}
		}
		if (fade.m_graded)
		{
			SiffRendererEm_FillGraded<SlPrimVertex_PosCol>(s_packet.m_pVertices, s_packet.m_pIndices, s_packet.m_baseVertex, fade, corners, colours, quad.m_depth, 0, coords);
			return;
		}
		for (int corner = 0; corner < 4; ++corner)
		{
			SlPrimVertex_PosCol& vertex = s_packet.m_pVertices[corner];
			vertex.m_position[0] = static_cast<float>(corners[corner][0] * kPositionScale);
			vertex.m_position[1] = static_cast<float>(corners[corner][1] * kPositionScale);
			vertex.m_position[2] = quad.m_depth;
			vertex.m_colour = ScaleAlpha(colours[corner], fade.m_alpha);
		}
		s_packet.m_pIndices[0] = s_packet.m_baseVertex;
		s_packet.m_pIndices[1] = s_packet.m_baseVertex + 1;
		s_packet.m_pIndices[2] = s_packet.m_baseVertex + 2;
		s_packet.m_pIndices[3] = s_packet.m_baseVertex;
		s_packet.m_pIndices[4] = s_packet.m_baseVertex + 2;
		s_packet.m_pIndices[5] = s_packet.m_baseVertex + 3;
		return;
	}
	SlPrimPacket_PosColTex packet;
	// the texture is a temporary of the test: released once, after the whole condition (PC)
	if (SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColTexBuffer(renderer->m_materials[quad.m_style][1].Get(), SlPrimitiveType_TriangleList, indexCount, vertexCount, packet, 1,
		SiffRendererEm_SetQuadTexture, quad.m_pTexture->m_pPackage->m_texture->GetTexture().Get()) == 0 || packet.m_pVertices == 0)
	{
		return;
	}
	const float uRange = quad.m_u[1] - quad.m_u[0];
	const float vRange = quad.m_v[3] - quad.m_v[0];
	for (int corner = 0; corner < 4; ++corner)
	{
		colours[corner] = quad.m_colours[corner].m_packed;
		if (quad.m_pScissor != 0)
		{
			coords[corner][0] = uRange * g_SiffRendererEm_QuadCorners[corner].m128_f32[0] + quad.m_u[0];
			coords[corner][1] = vRange * g_SiffRendererEm_QuadCorners[corner].m128_f32[1] + quad.m_v[0];
		}
		else
		{
			coords[corner][0] = quad.m_u[corner];
			coords[corner][1] = quad.m_v[corner];
		}
	}
	if (fade.m_graded)
	{
		SiffRendererEm_FillGraded<SlPrimVertex_PosColTex>(packet.m_pVertices, packet.m_pIndices, packet.m_baseVertex, fade, corners, colours, quad.m_depth, SiffRendererEm_GradedTexture, coords);
		return;
	}
	for (int corner = 0; corner < 4; ++corner)
	{
		SlPrimVertex_PosColTex& vertex = packet.m_pVertices[corner];
		vertex.m_position[0] = static_cast<float>(corners[corner][0] * kPositionScale);
		vertex.m_position[1] = static_cast<float>(corners[corner][1] * kPositionScale);
		vertex.m_position[2] = quad.m_depth;
		vertex.m_colour = ScaleAlpha(colours[corner], fade.m_alpha);
		vertex.m_texCoord[0] = coords[corner][0];
		vertex.m_texCoord[1] = coords[corner][1];
	}
	packet.m_pIndices[0] = packet.m_baseVertex;
	packet.m_pIndices[1] = packet.m_baseVertex + 1;
	packet.m_pIndices[2] = packet.m_baseVertex + 2;
	packet.m_pIndices[3] = packet.m_baseVertex;
	packet.m_pIndices[4] = packet.m_baseVertex + 2;
	packet.m_pIndices[5] = packet.m_baseVertex + 3;
}

// A texture object is drawn if its scissor (if any) is ready, in its colour scaled by its group's.
void SiffRendererEm_RenderKeyframeQuad(SiffRendererEm* renderer, const Siff::KeyFrame::KeyFrameData& state, const CTextureObject& object, const CObjectEntry* parent)
{
	const Siff::Object::TextureObject* const data = static_cast<const Siff::Object::TextureObject*>(object.GetData());
	const CScissorObject* const scissor = static_cast<const CScissorObject*>(data->m_pTarget);
	if (scissor != 0 && scissor->m_clipValid == 0)
	{
		return;
	}
	const unsigned int packed = state.m_colour;
	unsigned int red = packed & 0xFF;
	unsigned int green = packed >> 8 & 0xFF;
	unsigned int blue = packed >> 16 & 0xFF;
	unsigned int alpha = packed >> 24;
	if (parent != 0)
	{
		const unsigned int groupColour = static_cast<const CGroupObject*>(parent)->m_colour.m_value;
		if (groupColour != 0xFFFFFFFF)
		{
			alpha = alpha * ((groupColour >> 24) + 1) >> 8;
			blue = blue * ((groupColour >> 16 & 0xFF) + 1) >> 8;
			green = green * ((groupColour >> 8 & 0xFF) + 1) >> 8;
			red = red * ((groupColour & 0xFF) + 1) >> 8;
		}
	}
	if (alpha == 0)
	{
		return;
	}
	static SiffRenderQuad s_quad;
	s_quad.m_colours[0].m_v[0] = static_cast<unsigned char>(red);
	s_quad.m_colours[0].m_v[1] = static_cast<unsigned char>(green);
	s_quad.m_colours[0].m_v[2] = static_cast<unsigned char>(blue);
	s_quad.m_colours[0].m_v[3] = static_cast<unsigned char>(alpha);
	s_quad.m_colours[1] = s_quad.m_colours[0];
	s_quad.m_colours[2] = s_quad.m_colours[0];
	s_quad.m_colours[3] = s_quad.m_colours[0];
	s_quad.m_pKeyFrames = data->m_pKeyFrames;
	s_quad.m_originX = data->m_originX;
	s_quad.m_originY = data->m_originY;
	s_quad.m_pScissor = scissor;
	s_quad.m_style = data->m_style;
	s_quad.m_depth = renderer->m_styleDepths[s_quad.m_style];
	const ST_EmTextureEntry* const texture = data->m_pTexture;
	if (texture == 0)
	{
		return;
	}
	s_quad.m_pTexture = texture;
	SlSimdMath::SlVec(texture->m_insetUv[0], texture->m_insetUv[2], texture->m_insetUv[4], texture->m_insetUv[6]).Store(s_quad.m_u);
	SlSimdMath::SlVec(texture->m_insetUv[1], texture->m_insetUv[3], texture->m_insetUv[5], texture->m_insetUv[7]).Store(s_quad.m_v);
	object.GetLayer();
	SiffRendererEm_RenderQuad(renderer, object, s_quad);
}

// A Gouraud object: its four corner colours scaled by its colour and its group's. Its corners are kept in
// the order round the quad; the record's run top left, bottom left, top right, bottom right.
void SiffRendererEm_RenderKeyframeGouraud(SiffRendererEm* renderer, const Siff::KeyFrame::GouraudKeyFrameData& state, const CObjectEntry* parent, const CGouraudObject& object)
{
	static SiffRenderQuad s_quad;
	const Siff::Object::GouraudObject* const data = static_cast<const Siff::Object::GouraudObject*>(object.GetData());
	const CScissorObject* const scissor = static_cast<const CScissorObject*>(data->m_pTarget);
	if (scissor != 0 && scissor->m_clipValid == 0)
	{
		return;
	}
	const unsigned int packed = state.m_colour;
	unsigned int red = packed & 0xFF;
	unsigned int green = packed >> 8 & 0xFF;
	unsigned int blue = packed >> 16 & 0xFF;
	unsigned int alpha = packed >> 24;
	if (parent != 0)
	{
		const unsigned int groupColour = static_cast<const CGroupObject*>(parent)->m_colour.m_value;
		alpha = alpha * ((groupColour >> 24) + 1) >> 8;
		blue = blue * ((groupColour >> 16 & 0xFF) + 1) >> 8;
		green = green * ((groupColour >> 8 & 0xFF) + 1) >> 8;
		red = red * ((groupColour & 0xFF) + 1) >> 8;
	}
	// the corners in the key frame's order, the quad's colours in its own
	static const int GouraudRemap[4] = { 0, 3, 1, 2 };
	for (int corner = 0; corner < 4; ++corner)
	{
		const unsigned char* const scale = &state.m_cornerColours[corner * 4];
		SlColour<0, 1, 2, 3>& out = s_quad.m_colours[GouraudRemap[corner]];
		out.m_v[0] = static_cast<unsigned char>((scale[0] + 1) * red >> 8);
		out.m_v[1] = static_cast<unsigned char>((scale[1] + 1) * green >> 8);
		out.m_v[2] = static_cast<unsigned char>((scale[2] + 1) * blue >> 8);
		out.m_v[3] = static_cast<unsigned char>((scale[3] + 1) * alpha >> 8);
	}
	if (s_quad.m_colours[0].Alpha() == 0 && s_quad.m_colours[1].Alpha() == 0 && s_quad.m_colours[2].Alpha() == 0 && s_quad.m_colours[3].Alpha() == 0)
	{
		return;
	}
	s_quad.m_pKeyFrames = data->m_pKeyFrames;
	s_quad.m_originX = data->m_originX;
	s_quad.m_originY = data->m_originY;
	s_quad.m_pScissor = scissor;
	s_quad.m_style = data->m_style;
	s_quad.m_depth = renderer->m_styleDepths[s_quad.m_style];
	s_quad.m_pTexture = 0;
	object.GetLayer();
	SiffRendererEm_RenderQuad(renderer, object, s_quad);
}

void __fastcall SiffRendererEm_RenderString(Siff::Object::TextObject* text, int, SiffRendererEm* renderer, const unsigned short* string,
	const CTextObject* object)
{
	float minY = FLT_MAX;
	float minX = FLT_MAX;
	float maxY = FLT_MIN;
	float maxX = FLT_MIN;
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetTextureManager();
	const Siff::Font::FontData* const font = text->m_pFont;
	float y = -text->m_originY;
	const CSceneEntry* const scene = object->m_pScene;
	unsigned short wrapped[4096];
	if (font != 0 && string != 0)
	{
		if (*string == 0)
		{
			return;
		}
		float fit = 1.0f;
		const float* const m = object->m_transform.m_matrix;
		if (text->m_wrap)
		{
			const CScissorObject* const target = static_cast<const CScissorObject*>(text->m_pTarget);
			float width;
			if (text->m_alignment == 1)
			{
				const float left = m[2] - target->m_clipLeft;
				const float right = target->m_clipRight - m[2];
				width = SlMinFloat(&left, &right);
				width = width + width;
			}
			else
			{
				width = (target->m_clipLeft - m[2]) + (target->m_clipRight - target->m_clipLeft);
			}
			const float scaled = width + width * (1.0f - m[0]);
			FontData_WrapText(wrapped, string, font, scaled / font->m_scaleX);
			string = wrapped;
		}
		if (text->m_shrinkToFit)
		{
			const float limit = text->m_fitWidth * scene->m_pixelWidth;
			const float width = static_cast<float>(FontData_GetTextWidth(font, string));
			if (width != 0.0f && limit <= width)
			{
				fit = limit / width;
			}
		}
		const float scaleX = font->m_scaleX * fit;
		const float scaleY = font->m_scaleY;
		// not in the original: to the screen, faded beside the 16:9 area (SiffScreenFit.h)
		const SiffScreenFit::Fit screenFit = SiffScreenFit::ForDrawnWindow(object);
		const bool anywhere = ShownBesideArea(object);
		const bool fadeX = !screenFit.m_x.None() && !anywhere;
		const bool fadeY = !screenFit.m_y.None() && !anywhere;
		while (string != 0)
		{
			if (*string == 0)
			{
				break;
			}
			unsigned int count = 0;
			for (const unsigned short* c = string; *c != 0 && *c != '\n'; ++c)
			{
				++count;
			}
			float x = -text->m_originX;
			if (text->m_alignment == 1)
			{
				x -= static_cast<float>(font->GetStringWidth(string)) * scaleX * 0.5f;
			}
			else if (text->m_alignment == 2)
			{
				x -= static_cast<float>(font->GetStringWidth(string)) * scaleX;
			}
			for (unsigned int i = 0; i < count; ++i, ++string)
			{
				const Siff::Font::Glyph* const glyph = FontData_FindGlyph(font, *string);
				if (glyph == 0)
				{
					continue;
				}
				float kerning = 0.0f;
				if (glyph->m_flags != 0)
				{
					const ST_EmTextureEntry* texture = glyph->m_pTexture;
					if (texture == 0)
					{
						texture = object->m_pSceneData->m_textures.GetTexture(0);
						if (texture == 0)
						{
							return;
						}
					}
					float top = y + scaleY * static_cast<float>(-glyph->m_bearingY);
					if (i != 0)
					{
						kerning = static_cast<float>(FontData_GetKerning(font, string[0], string[-1])) * scaleX;
					}
					const float left = kerning + x + static_cast<float>(glyph->m_bearingX) * scaleX;
					const float quadWidth = static_cast<float>(glyph->m_quadWidth) * scaleX;
					const float quadHeight = static_cast<float>(glyph->m_quadHeight) * scaleY;
					const float right = left + quadWidth;
					const float bottom = top + quadHeight;
					const float u0 = glyph->m_u0;
					const float u1 = glyph->m_u1;
					const float v0 = glyph->m_v0;
					const float v1 = glyph->m_v1;
					float corners[4][2] =
					{
						{ left * m[0] + top * m[1] + m[2], left * m[3] + top * m[4] + m[5] },
						{ right * m[0] + top * m[1] + m[2], right * m[3] + top * m[4] + m[5] },
						{ right * m[0] + bottom * m[1] + m[2], right * m[3] + bottom * m[4] + m[5] },
						{ left * m[0] + bottom * m[1] + m[2], left * m[3] + bottom * m[4] + m[5] }
					};
					SlPrimPacket_PosColTex packet;
					const float uRange = u1 - u0;
					const float vRange = v1 - v0;
					const float perWidth = 1.0f / (corners[1][0] - corners[0][0]);
					const float perHeight = 1.0f / (corners[3][1] - corners[0][1]);
					for (int corner = 3; corner >= 0; --corner)
					{
						if (!(corners[corner][1] > minY))
						{
							minY = corners[corner][1];
						}
						if (!(corners[corner][0] > minX))
						{
							minX = corners[corner][0];
						}
						if (!(maxY > corners[corner][1]))
						{
							maxY = corners[corner][1];
						}
						if (!(maxX > corners[corner][0]))
						{
							maxX = corners[corner][0];
						}
					}
					// (not in the original) the letter's share in the 16:9 area
					float shown = 1.0f;
					for (int axis = 0; axis < 2; ++axis)
					{
						if (axis == 0 ? fadeX : fadeY)
						{
							float low = corners[0][axis];
							float high = corners[0][axis];
							for (int corner = 1; corner < 4; ++corner)
							{
								low = corners[corner][axis] < low ? corners[corner][axis] : low;
								high = corners[corner][axis] > high ? corners[corner][axis] : high;
							}
							const float size = axis == 0 ? screenFit.m_x.m_size : screenFit.m_y.m_size;
							low /= size;
							high /= size;
							shown *= SiffScreenFit::InsideShare(low, high) * SiffScreenFit::BesideFade((low + high) * 0.5f);
						}
					}
					unsigned int got = 0;
					if (shown > 0.0f)
					{
						const SlResPtr<SlTexture> page = texture->m_pPackage->m_texture->GetTexture();
						got = SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColTexBuffer(renderer->m_materials[text->m_style][1].Get(), SlPrimitiveType_TriangleList, 6, 4,
							packet, 1, SiffRendererEm_SetQuadTexture, page.Get());
					}
					if (got != 0)
					{
						packet.m_pVertices[0].m_texCoord[0] = u0;
						packet.m_pVertices[0].m_texCoord[1] = v0;
						packet.m_pVertices[1].m_texCoord[0] = u1;
						packet.m_pVertices[1].m_texCoord[1] = v0;
						packet.m_pVertices[2].m_texCoord[0] = u1;
						packet.m_pVertices[2].m_texCoord[1] = v1;
						packet.m_pVertices[3].m_texCoord[0] = u0;
						packet.m_pVertices[3].m_texCoord[1] = v1;
						for (int corner = 3; corner >= 0; --corner)
						{
							packet.m_pVertices[corner].m_position[0] = static_cast<float>(SiffScreenFit::ToScreen(corners[corner][0], screenFit.m_x) * kPositionScale);
							packet.m_pVertices[corner].m_position[1] = static_cast<float>(SiffScreenFit::ToScreen(corners[corner][1], screenFit.m_y) * kPositionScale);
							packet.m_pVertices[corner].m_position[2] = 0.0f;
							packet.m_pVertices[corner].m_colour = ScaleAlpha(g_SiffRendererEm_TextColour.m_packed, shown);
							const CScissorObject* const target = static_cast<const CScissorObject*>(text->m_pTarget);
							if (target != 0)
							{
								const float cx = corners[corner][0] < target->m_clipLeft ? target->m_clipLeft
									: (corners[corner][0] > target->m_clipRight ? target->m_clipRight : corners[corner][0]);
								const float cy = corners[corner][1] < target->m_clipTop ? target->m_clipTop
									: (corners[corner][1] > target->m_clipBottom ? target->m_clipBottom : corners[corner][1]);
								if (corners[corner][0] != cx || corners[corner][1] != cy)
								{
									const float u = (cx - corners[0][0]) * perWidth;
									packet.m_pVertices[corner].m_texCoord[0] = u * uRange + packet.m_pVertices[0].m_texCoord[0];
									const float v = (cy - corners[0][1]) * perHeight;
									packet.m_pVertices[corner].m_texCoord[1] = v * vRange + packet.m_pVertices[0].m_texCoord[1];
									packet.m_pVertices[corner].m_position[0] = static_cast<float>(SiffScreenFit::ToScreen(cx, screenFit.m_x) * kPositionScale);
									packet.m_pVertices[corner].m_position[1] = static_cast<float>(SiffScreenFit::ToScreen(cy, screenFit.m_y) * kPositionScale);
								}
							}
						}
						packet.m_pIndices[0] = packet.m_baseVertex;
						packet.m_pIndices[1] = packet.m_baseVertex + 1;
						packet.m_pIndices[2] = packet.m_baseVertex + 2;
						packet.m_pIndices[3] = packet.m_baseVertex;
						packet.m_pIndices[4] = packet.m_baseVertex + 2;
						packet.m_pIndices[5] = packet.m_baseVertex + 3;
					}
				}
				x = static_cast<float>(glyph->m_advance) * scaleX + kerning + x;
			}
			if (*string != 0)
			{
				++string;
			}
			y = static_cast<float>(font->m_lineHeight) * scaleY + y;
		}
		// (not in the original: on the screen, not only in its 16:9 area)
		if (!(maxX < SiffScreenFit::First(screenFit.m_x) || SiffScreenFit::Last(screenFit.m_x) < minX ||
			maxY < SiffScreenFit::First(screenFit.m_y) || SiffScreenFit::Last(screenFit.m_y) < minY))
		{
			const_cast<CTextObject*>(object)->m_onScreen = 1;
			return;
		}
	}
	const_cast<CTextObject*>(object)->m_onScreen = 0;
}

void __fastcall SiffRendererEm_RenderKeyframeText(const Siff::KeyFrame::KeyFrameData* frame, const CTextObject* object, SiffRendererEm* renderer,
	const CGroupObject* group, CStringGenerator* generator, Siff::Object::TextObject* text)
{
	unsigned char generated[4096];
	unsigned short wide[4096];
	const CScissorObject* const target = static_cast<const CScissorObject*>(text->m_pTarget);
	if (target != 0 && target->m_clipValid == 0)
	{
		return;
	}
	unsigned int red = frame->m_red;
	unsigned int green = frame->m_green;
	unsigned int blue = frame->m_blue;
	unsigned int alpha = frame->m_alpha;
	if (group != 0)
	{
		const SlColour<0, 1, 2, 3> modulate(group->m_colour.m_value);
		if (modulate.m_packed != 0xFFFFFFFF)
		{
			alpha = alpha * (modulate.m_v[3] + 1) >> 8;
			blue = blue * (modulate.m_v[2] + 1) >> 8;
			green = green * (modulate.m_v[1] + 1) >> 8;
			red = (modulate.m_v[0] + 1) * red >> 8;
		}
	}
	if (alpha == 0)
	{
		return;
	}
	g_SiffRendererEm_TextColour.m_v[0] = static_cast<unsigned char>(red);
	g_SiffRendererEm_TextColour.m_v[1] = static_cast<unsigned char>(green);
	g_SiffRendererEm_TextColour.m_v[2] = static_cast<unsigned char>(blue);
	g_SiffRendererEm_TextColour.m_v[3] = static_cast<unsigned char>(alpha);
	if (generator != 0)
	{
		generator->GenerateString(generated);
		CText_Utf8ToWide(wide, reinterpret_cast<const char*>(generated));
	}
	else if (text->m_pFont != 0 && text->m_pString != 0)
	{
		CText_Utf8ToWide(wide, text->m_pString);
	}
	SiffRendererEm_RenderString(text, 0, renderer, wide, object);
}

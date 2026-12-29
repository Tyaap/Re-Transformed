#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeLensFlareNode.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTexture.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlLight.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlSampler.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneManager/Common/SlSceneTaskList.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlLensFlareClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlCore/Common/SlStringT.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFxManager.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include <d3d9.h>
#include <math.h>
#include <new>
#include <string.h>
#include <windows.h>
#include <intrin.h>

// m_flareBits.rebuild as a mask, for the changes made in one step
const long kFlareFlag_Rebuild = 0x10000;

// A lens flare definition holds the flare's description and its texture; an instance holds one render
// task per window (m_pFlareData) and a scene entity that places it in the scene (m_sceneTask). The
// tasks live on the render thread, so everything that touches them is queued.

class SeMenu;

// The resources every lens flare task shares: a vertex declaration and a material
namespace
{
	SlLensFlareResources* g_pSlLensFlareResources;  // 0x00BC4054

	// one corner of a flare element in the task's vertex stream
	struct SlLensFlareVertex
	{
		float x;
		float y;
		float z;
		float r;
		float g;
		float b;
		float a;
		float u;
		float v;
	};
}

int g_SlLensFlareWaitForQuery;  // 0x00BC4058 (never set in this build)
int g_SlLensFlareTaskNumber;  // 0x00BC4064

int SeDefinitionLensFlareNode::OnCreatedObjectFromFile()
{
	MarkInstancesDirty();
	return 1;
}

// loaded from a file: shown (its no-render-callback flag cleared) and marked dirty
int SeInstanceLensFlareNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	MarkDirty();
	return 1;
}

void SeInstanceLensFlareNode::MarkDirty()
{
	// (m_flareFlags: changed in one step, not in the original: the main and the render thread each change bits of it)
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_flareFlags), kFlareFlag_Rebuild);
}

// OnRegisterAttributes: the editor attributes of the flare: its texture (picked from the texture
// definitions) and texture name, the overall colour / aspect / brightness / scale, the occlusion
// query, and for each of the 16 elements its position, X / Y scale range, aspect ratio, alpha
// range, colour, texture rectangle, flags and glint.
void SeDefinitionLensFlareNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const texture = attributes->AddChild("Texture", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_texture, 1, -1, -1, 0);
	texture->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("TextureName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_textureName, 1, -1, -1, 0);
	attributes->AddChild("ColourMul", SeDataType(0x110, 0, 0x7FFFFFFF), &m_state.m_colourMul, 1, -1, -1, 0);
	attributes->AddChild("StrectchAspect", SeDataType(0x305, 0, 0x7FFFFFFF), &m_state.m_stretchAspect, 1, -1, -1, 0);
	attributes->AddChild("AspectRatio", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_state.m_aspectRatio, 1, -1, -1, 0);
	SeAttribute* child = attributes->AddChild("MaxLightBrightness", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_state.m_maxLightBrightness, 1, -1, -1, 0);
	child->m_text = "Max Brightness From Light-Colour";
	child = attributes->AddChild("BrightnessMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_state.m_brightnessMul, 1, -1, -1, 0);
	child->m_text = "Overall Brightness Multiplier";
	child = attributes->AddChild("ScaleMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_state.m_scaleMul, 1, -1, -1, 0);
	child->m_text = "Overall Scale Multiplier";
	attributes->AddChild("OccluderMaxPixels", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_occluderMaxPixels, 1, -1, -1, 0);
	attributes->AddChild("OccluderSize", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_occluderSize, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 16; ++i)
	{
		SlLensFlareElement& element = m_state.m_elements[i];
		SlStringT<char> name;
		name.Sprintf("Flare%02i_Pos", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_pos, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_ScaleMinX", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_scaleMinX, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_ScaleMaxX", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_scaleMaxX, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_ScaleMinY", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_scaleMinY, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_ScaleMaxY", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_scaleMaxY, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_AspectRatio", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_aspectRatio, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_AlphaMin", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_alphaMin, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_AlphaMax", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_alphaMax, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_Colour", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20011, 0, 0x7FFFFFFF), &element.m_colour, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_UVs", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20010, 0, 0x7FFFFFFF), &element.m_uvs, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_Flags", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20005, 0, 0x7FFFFFFF), &element.m_flags, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_GlintScale", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_glintScale, 1, -1, -1, 0);
		name.Sprintf("Flare%02i_GlintOffset", i);
		attributes->AddChild(name.AsChar(), SeDataType(0x20007, 0, 0x7FFFFFFF), &element.m_glintOffset, 1, -1, -1, 0);
	}
}

void SeInstanceLensFlareNode::OnDeactivateRender()
{
	SeGraphNode::OnDeactivateRender();
}

void SeInstanceLensFlareNode::OnActivateRender()
{
	SeGraphNode::OnActivateRender();
}

int SeInstanceLensFlareNode::OnPostLoadResolve()
{
	return SeInstanceTransformNode::OnPostLoadResolve();
}

void SlSceneTask_LensFlare::BeginOcclusionQuery(SlRenderContext& context)
{
	if (m_pQuery != 0)
	{
		m_pQuery->Issue(D3DISSUE_BEGIN);
	}
}

void SlSceneTask_LensFlare::EndOcclusionQuery(SlRenderContext& context)
{
	if (m_pQuery != 0)
	{
		m_pQuery->Issue(D3DISSUE_END);
	}
}

// The render task
unsigned int SlSceneTask_LensFlare::GetOcclusionResult(SlRenderContext& context, int wait)
{
	if (m_pQuery == 0)
	{
		context.m_pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_pQuery);
	}
	unsigned int result = 0;
	if (m_pQuery != 0)
	{
		const HRESULT status = m_pQuery->GetData(&result, 4, D3DGETDATA_FLUSH);
		if (m_pQuery != 0)
		{
			if (wait == 0)
			{
				if (m_pQuery->GetData(&result, 4, D3DGETDATA_FLUSH) != 0)
				{
					return 0;
				}
			}
			else if (status != 0)
			{
				while (m_pQuery->GetData(&result, 4, D3DGETDATA_FLUSH) == S_FALSE)
				{
				}
			}
		}
	}
	return result;
}

// Not in the original: the share of a query's quad that was seen (no pixel covered: none)
static float SlLensFlare_VisibleShare(unsigned int samples, float pixels)
{
	if (pixels <= 0.0f)
	{
		return 0.0f;
	}
	const float share = static_cast<float>(samples) / pixels;
	return share < 1.0f ? share : 1.0f;
}

// Not in the original: the original (GetOcclusionResult without waiting) read the last frame's query and began it
// again at once; an answer not back yet read as no samples (the flare hidden), and the query begun again lost it. With
// several frames in flight (high frame rates, DXVK) most answers were not back a frame later, so the flare flickered
// or stayed hidden. Here a query in flight is left to finish, and the newest answer read is kept meanwhile.
int SlSceneTask_LensFlare::PollOcclusion(SlRenderContext& context)
{
	if (m_pQuery == 0)
	{
		context.m_pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_pQuery);
		m_queryInFlight = 0;
	}
	if (m_pQuery == 0)
	{
		return 0;
	}
	if (m_queryInFlight == 0)
	{
		return 1;
	}
	DWORD samples = 0;
	const HRESULT status = m_pQuery->GetData(&samples, sizeof(samples), 0);
	if (status == S_FALSE)
	{
		++SeTickRate::g_statFlarePending;
		return 0;
	}
	m_queryInFlight = 0;
	if (status == S_OK)
	{
		m_lastSamples = samples;
		m_visibleShare = SlLensFlare_VisibleShare(samples, m_queryPixels);
		++SeTickRate::g_statFlareRead;
	}
	return 1;
}

// Read back from a file: the flare is rebuilt.
void SeInstanceLensFlareNode::OnDeSerialised()
{
	MarkDirty();
}

void SeInstanceLensFlareNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void SlLensFlareDeviceListener::OnDeviceReset(SlRenderContext& context)
{
	SlSceneTask_LensFlare* const owner = m_pOwner;
	if (owner != 0 && owner->m_pQuery == 0)
	{
		context.m_pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &owner->m_pQuery);
	}
}

void SlLensFlareDeviceListener::OnDeviceLost(SlRenderContext&)
{
	SlSceneTask_LensFlare* const owner = m_pOwner;
	if (owner != 0 && owner->m_pQuery != 0)
	{
		owner->m_pQuery->Release();
		owner->m_pQuery = 0;
	}
	if (owner != 0)
	{
		owner->m_queryInFlight = 0;
	}
}

// The description
SlLensFlareState::SlLensFlareState()
{
	static const __m128 s_white = { 1.0f, 1.0f, 1.0f, 1.0f };
	static const __m128 s_wholeTexture = { 0.0f, 0.0f, 1.0f, 1.0f };
	m_colourMul = s_white;
	m_brightnessMul = 1.0f;
	m_aspectRatio = 1.0f;
	m_maxLightBrightness = 3.0f;
	m_textureHash = 0;
	m_scaleMul = 1.0f;
	m_stretchAspect = 1;
	memset(m_elements, 0, sizeof(m_elements));
	const __m128 wholeTexture = s_wholeTexture;
	int i = 0;
	do
	{
		m_elements[i].SetDefaults(wholeTexture);
		++i;
	} while (i < 16);
	m_debugFill528 = 0xBAADF00D;
	m_debugFill52C = 0xBAADF00D;
}

void SlLensFlareState::Copy(const SlLensFlareState& other)
{
	int i = 0;
	do
	{
		m_elements[i] = other.m_elements[i];
		++i;
	} while (i < 16);
	m_colourMul = other.m_colourMul;
	m_textureHash = other.m_textureHash;
	m_brightnessMul = other.m_brightnessMul;
	m_stretchAspect = other.m_stretchAspect;
	m_aspectRatio = other.m_aspectRatio;
	m_maxLightBrightness = other.m_maxLightBrightness;
	m_scaleMul = other.m_scaleMul;
	m_debugFill528 = other.m_debugFill528;
	m_debugFill52C = other.m_debugFill52C;
}

// The definition
SeDefinitionLensFlareNode::SeDefinitionLensFlareNode()
{
	m_occluderSize = 1.0f;
	m_textureHash = 0;
	m_state.m_elements[0].m_scaleMaxX = 0.25f;
	m_occluderMaxPixels = 128;
	m_state.m_elements[0].m_scaleMaxY = 0.25f;
	m_lastVisibleSamples = -1;
}

SE_RTTI* SeDefinitionLensFlareNode::GetSE_RTTI() const  // 0x005312B0
{
	return &SeDefinitionLensFlareNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionLensFlareNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionLensFlareNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionLensFlareNode::GetManager() const  // 0x005312C0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionLensFlareNode::GetManagerListVisible()  // 0x005312E0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionLensFlareNode::GetMetaFileSerialise() const  // 0x005312F0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionLensFlareNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00531300
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeDefinitionLensFlareNode::OnScheduledForDeletion()
{
	m_texture = 0;
	SlStringT<char>::IntDeleteAll(m_textureName);
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

// The instance
SeInstanceLensFlareNode::SeInstanceLensFlareNode()
{
	m_flareFlags = 0;
	m_flareFlagsLow = 0xF03F;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
}

SE_RTTI* SeInstanceLensFlareNode::GetSE_RTTI() const  // 0x005313B0
{
	return &SeInstanceLensFlareNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceLensFlareNode::GetSE_RTTIPtr() const
{
	return &SeInstanceLensFlareNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceLensFlareNode::GetManager() const  // 0x005313C0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceLensFlareNode::GetManagerListVisible()  // 0x005313E0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceLensFlareNode::GetMetaFileSerialise() const  // 0x005313F0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceLensFlareNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00531400
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeInstanceLensFlareNode::ReleaseSceneTask(SlRenderContext&, void*)
{
	if (m_sceneTask.Get() != 0)
	{
		m_sceneTask->m_pNode = 0;
		m_sceneTask = SlSceneRef<SeSceneManagerTask>();
	}
}

// a new instance named as asked, or after the definition with its uid as the stamp.
SePtr<SeInstanceNode> SeDefinitionLensFlareNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceLensFlareNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceLensFlareNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceLensFlareNode>(this, GetName(), m_uid);
	}
	SeInstanceLensFlareNode* const node = instance.Get();
	InstanceDataAndHeirarchy(node, parent, flags);
	InstanceData(node);
	return SePtr<SeInstanceNode>(node);
}

// every instance of the definition rebuilds its flare (m_flareFlags 0x10000).
// A loaded definition does that at once.
void SeDefinitionLensFlareNode::MarkInstancesDirty()
{
	for (unsigned int i = 0; i < GetInstances()->GetSize(); ++i)
	{
		// the instances of a lens flare definition are lens flare instances
		static_cast<SeInstanceLensFlareNode*>(GetInstance(i).Get())->MarkDirty();
	}
}

// The window's getters the flare uses
SlResPtr<SlTexture> SeWindowNode::GetTargetTexture(SlRenderContext&) const
{
	const SlResPtr<SlTexture> fallback(g_SlDefaultColourTarget);
	return m_renderTargets[0].Get() != 0 && m_renderTargets[0]->GetTexture() != SlResPtr<SlTexture>() ? m_renderTargets[0]->GetTexture() : SlResPtr<SlTexture>(fallback);
}

SlResPtr<SlTexture> SeWindowNode::GetDepthTexture(SlRenderContext&) const
{
	const SlResPtr<SlTexture> fallback(g_SlDefaultDepthTarget);
	return m_renderTargets[1].Get() != 0 && m_renderTargets[1]->GetTexture() != SlResPtr<SlTexture>() ? m_renderTargets[1]->GetTexture() : SlResPtr<SlTexture>(fallback);
}

SlSceneRef<SlSceneTask> SeWindowNode::GetLastTask() const
{
	SlSceneTask* const task = m_bRenderDeferred != 0 ? m_screenLastTask.Get() : m_lastTask.Get();
	return SlSceneRef<SlSceneTask>(task);
}

// a task went away: the material's texture must not stay referenced by it
void SlLensFlareResources::SetMissingTexture_Task(SlRenderContext& context, void*)
{
	const SlResPtr<SlSampler> sampler = m_material->GetSampler(context, 0);
	const unsigned int hash = SlStringIdHash<38>::Calc("missingtexture.missingtexture.texture", kFnvOffsetBasis);
	sampler->SetTexture(context, SlResourceDatabase::FindResourceByHash<SlTexture>(hash, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1));
}

void SlLensFlareResources::SetDefaultTexture_Task(SlRenderContext& context, void*)
{
	const SlResPtr<SlSampler> sampler = m_material->GetSampler(context, 0);
	sampler->SetTexture(context, SlResourceDatabase::FindResourceByHash<SlTexture>(SlStringIdHash<19>::Calc("simpletex.material",
		kFnvOffsetBasis), SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1));
}

// OnPostLoadResolve: a texture known only by its name hash is looked up after loading; 0 when it is not
// there (yet).
int SeDefinitionLensFlareNode::OnPostLoadResolve()
{
	if (m_texture.Get() == 0 && m_textureHash != 0)
	{
		SeManagerBase* const manager = SeTextureManager::ms_pSE_RTTI_SINGLETON;
		const SePtr<SeDefinitionTextureNode> found = manager->FindDefinition(m_textureHash);
		SeDefinitionTextureNode* const texture = found.Get();
		if (texture == 0 || texture->DerivesFrom(SeDefinitionTextureNode::m_SE_RTTI) == 0)
		{
			return 0;
		}
		m_state.m_textureHash = m_textureHash;
		const char* const name = texture->GetName();
		SlStringT<char>::IntAssign(m_textureName, name, SlStringT<char>::IntGetLength(name));
		m_texture = SePtr<SeDefinitionTextureNode>(texture);
		MarkInstancesDirty();
	}
	return 1;
}

// makes the scene entity the first time, places it in the scene once and switches the tasks on
void SeInstanceLensFlareNode::Attach_Task(SlRenderContext&, void*)
{
	if (m_sceneTask.Get() == 0)
	{
		m_sceneTask = SeSceneManagerTask::Create();
		m_sceneTask->m_pNode = this;
		m_sceneTask->SetLayerMask(SlSceneLayer_Views | SlSceneLayer_Camera);
		m_sceneTask->SetRenderMask(SlSceneLayer_Lights);
		m_sceneTask->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
		m_sceneTask->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
		m_sceneTask->m_sortKey = 0xFFFFFFFE;
		m_sceneTask->m_sortKey2 = 0xFFFFFFFF;
		m_sceneTask->m_passFlags = SlScenePass_Translucent;
		SeSceneManagerTask* const task = m_sceneTask.Get();
		m_flareFlagsLow = 0x3F;
		if (task != 0)
		{
			const unsigned int mask = task->m_layerMask | SlSceneLayer_Views;
			task->SetLayerMask(mask);
		}
	}
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task != 0 && (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		task->m_pNode = this;
		SeSceneManagerTask* const entity = m_sceneTask.Get();
		entity->m_boundingSphere = g_SlVector4_Origin;
		entity->m_matrix.row[0] = m_world.row[0];
		entity->m_matrix.row[1] = m_world.row[1];
		entity->m_matrix.row[2] = m_world.row[2];
		entity->m_matrix.row[3] = m_world.row[3];
		entity->UpdateCullSphere();
		SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_sceneTask));
		m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
	}
	if (m_pFlareData != 0)
	{
		for (SlLensFlareData::iterator it = m_pFlareData->begin(); it != m_pFlareData->end(); ++it)
		{
			if (it->second.Get() != 0)
			{
				it->second->m_enabled = 1;
			}
		}
	}
}

// moves the scene entity to the node's new world matrix, and the flares to its position
void SeInstanceLensFlareNode::UpdateMatrix_Task(SlRenderContext&, void*)
{
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	if (entity != 0 && (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		entity->m_boundingSphere = g_SlVector4_Origin;
		entity->m_matrix.row[0] = m_world.row[0];
		entity->m_matrix.row[1] = m_world.row[1];
		entity->m_matrix.row[2] = m_world.row[2];
		entity->m_matrix.row[3] = m_world.row[3];
		entity->UpdateCullSphere();
		if (m_pFlareData != 0)
		{
			for (SlLensFlareData::iterator it = m_pFlareData->begin(); it != m_pFlareData->end(); ++it)
			{
				SlSceneTask_LensFlare* const task = it->second.Get();
				if (task != 0)
				{
					task->m_fixedPosition = m_world.row[3];
					SlSimdMath::SetW(SlSimdMath::SlVec(task->m_fixedPosition), ::g_SlVector4_One).Store(task->m_fixedPosition);
					it->second->m_hasFixedPosition = 1;
				}
			}
		}
	}
}

void SeInstanceLensFlareNode::Detach_Task(SlRenderContext&, void*)
{
	SeSceneManagerTask* const task = m_sceneTask.Get();
	if (task != 0 && (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		task->m_pNode = 0;
		SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_sceneTask));
		m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
	}
	if (m_pFlareData != 0)
	{
		for (SlLensFlareData::iterator it = m_pFlareData->begin(); it != m_pFlareData->end(); ++it)
		{
			if (it->second.Get() != 0)
			{
				it->second->m_enabled = 0;
			}
		}
	}
}

void SeInstanceLensFlareNode::OnAddedToGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::Attach_Task, 0, 0);
}

void SeInstanceLensFlareNode::OnRemovedFromGraph()
{
	SeGraphNode::OnRemovedFromGraph();
	SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::Detach_Task, 0, 0);
}

void SlSceneTask_LensFlare::SetTarget(SlRenderContext&, const SlResPtr<SlTexture>& target)
{
	m_renderTarget.m_colour[0].m_texture = target;
	const unsigned int height = target->m_height;
	const unsigned int width = target->m_width;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

// the flare's screen position from the first shadow-casting light of the camera's layers (a
// directional one is placed 5000 units against its direction; a fixed position overrides it), one quad
// per visible element written into the buffer being filled, then that buffer drawn into the task's
// target. The two buffers alternate, and the visibility is measured again for the next frame.
void SlSceneTask_LensFlare::Process(SlRenderContext& context, SlSceneManager* manager)
{
	using SlSimdMath::SlVec;
	if (context.m_pWindow != 0 && manager != 0 && m_sceneCamera.Get() != 0)
	{
		SlSceneLight* light = 0;
		const unsigned int lightCount = g_SlScene_GiState != 0 ? 0 : manager->m_lightCount;
		for (unsigned int i = 0; i < lightCount; ++i)
		{
			SlSceneLight* const candidate = manager->m_lights[i].Get();
			if (candidate != 0)
			{
				const unsigned int mask = m_sceneCamera->m_gatherMask;
				if (mask != 0 && (candidate->m_layerMask & mask) != 0 && candidate->m_castShadows != 0)
				{
					light = candidate;
					break;
				}
			}
		}
		float facing = 1.0f;
		SlVec position;
		if (m_hasFixedPosition == 0 && light != 0 && light->m_light.Get() != 0)
		{
			if (light->m_light->m_type == SlLightType_Directional)
			{
				position = SlVec(m_sceneCamera->m_worldMatrix.row[3]) + SlVec(light->m_matrix.row[2]) * -5000.0f;
			}
			else
			{
				position = SlVec(light->m_matrix.row[3]);
			}
		}
		else
		{
			position = m_fixedPosition;
		}
		const SlVec x = SlSimdMath::SplatX(position);
		const SlVec y = SlSimdMath::SplatY(position);
		const SlVec z = SlSimdMath::SplatZ(position);
		const SlVec clip = SlVec(context.m_worldViewProjection.row[3]) + SlVec(context.m_worldViewProjection.row[2]) * z +
			(SlVec(context.m_worldViewProjection.row[1]) * y + SlVec(context.m_worldViewProjection.row[0]) * x);
		const SlVec screen = clip / SlSimdMath::SplatW(clip);
		const SlVec toFlare = SlVec(context.m_worldView.row[3]) + SlVec(context.m_worldView.row[2]) * z +
			(SlVec(context.m_worldView.row[1]) * y + SlVec(context.m_worldView.row[0]) * x);
		const float towards = -SlSimdMath::Normalise3(toFlare).Z();
		if (light != 0)
		{
			if (light->m_light->m_type == SlLightType_Directional)
			{
				const SlVec forward = SlSimdMath::Normalise3(SlVec(m_sceneCamera->m_worldMatrix.row[2]));
				facing = SlSimdMath::Dot3(SlSimdMath::Normalise3(SlVec(light->m_matrix.row[2])), forward).X();
			}
		}
		if (towards > 0.0f && facing > 0.0f)
		{
			const SlVec lightColour = light != 0 ? SlVec(light->m_light->m_colour) : SlVec(::g_SlVector4_One);
			const SlVec lengthSq = SlSimdMath::Dot3(lightColour, lightColour);
			const SlVec inverse = SlSimdMath::SplatX(SlSimdMath::InvLength(lengthSq));
			float brightness = (inverse * lengthSq).X();
			if (brightness < 0.0f)
			{
				brightness = 0.0f;
			}
			else if (brightness > m_state.m_maxLightBrightness)
			{
				brightness = m_state.m_maxLightBrightness;
			}
			const float intensity = m_state.m_brightnessMul * m_visibility;
			const SlVec colour = SlSimdMath::SetW(inverse * lightColour * brightness * intensity, SlSimdMath::SplatW(SlVec(::g_SlVector4_One))) * SlVec(m_state.m_colourMul);
			const float towardsClamped = towards < 0.0f ? 0.0f : (towards > 1.0f ? 1.0f : towards);
			const float facingClamped = facing < 0.0f ? 0.0f : (facing > 1.0f ? 1.0f : facing);
			SlResPtr<SlPrimitive>& primitive = m_primitives[m_bufferIndex];
			const SlResPtr<SlVertexStream> vertexStream = primitive->m_streams[0];
			const SlResPtr<SlIndexStream> indexStream = primitive->m_indices;
			if (vertexStream.Get() != 0 && indexStream.Get() != 0 && m_viewport.m_height != 0)
			{
				const float aspect = static_cast<float>(m_viewport.m_height) / static_cast<float>(static_cast<int>(m_viewport.m_width));
				SlVertexStreamLockResult vertexLock;
				vertexLock.stride = vertexStream->m_stride;
				// Not in the original: new memory for each drawing (the GPU may still have the one before last to draw,
				// SeParticleSystem.cpp)
				vertexStream->m_platform.Lock(context, 0, vertexLock.stride << 6, &vertexLock, true);
				SlIndexStreamLockResult indexLock;
				indexLock.indexSize = indexStream->m_indexSize;
				indexStream->m_platform.Lock(context, 0, 192, &indexLock, true);
				if (vertexLock.data != 0 && indexLock.data != 0)
				{
					::SlLensFlareVertex* vertex = static_cast<::SlLensFlareVertex*>(vertexLock.data);
					unsigned short* index = static_cast<unsigned short*>(indexLock.data);
					unsigned int quads = 0;
					unsigned int base = 0;
					for (unsigned int i = 0; i < 16; ++i)
					{
						const SlLensFlareElement& element = m_state.m_elements[i];
						if (element.m_scaleMaxX <= 0.0f || element.m_scaleMaxY <= 0.0f)
						{
							continue;
						}
						const float centreX = -(screen.X() * element.m_pos);
						const float centreY = -(screen.Y() * element.m_pos);
						float alpha = 1.0f;
						float fade = 0.0f;
						float blend = 0.0f;
						if (element.m_radialFade == 0)
						{
							fade = towardsClamped < 0.0f ? 0.0f : (towardsClamped > 1.0f ? 1.0f : towardsClamped);
							blend = m_visibility * towardsClamped;
							blend = blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend);
						}
						else if (element.m_glintScale != 0.0f)
						{
							const float distance = sqrt(centreX * centreX + centreY * centreY);
							float phase = distance / element.m_glintScale - element.m_glintOffset;
							phase = phase < 0.0f ? 0.0f : (phase > 1.0f ? 1.0f : phase);
							fade = cos(phase * kTwoPi) * -0.5f + 0.5f;
							blend = fade * m_visibility;
							blend = blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend);
						}
						if (element.m_alphaLerp != 0)
						{
							alpha = (1.0f - fade) * element.m_alphaMin + element.m_alphaMax * fade;
							alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
						}
						alpha *= facingClamped;
						const float inverseBlend = 1.0f - blend;
						const float zero = 0.0f;
						float value = inverseBlend * element.m_scaleMinX + element.m_scaleMaxX * blend;
						const float width = SlMax(zero, value) * m_state.m_scaleMul;
						value = blend * element.m_scaleMaxY + element.m_scaleMinY * inverseBlend;
						const float height = SlMax(zero, value) * m_state.m_scaleMul;
						float directionX = 0.0f;
						float directionY = 1.0f;
						if (element.m_noRotation == 0)
						{
							const float length = sqrt(screen.X() * screen.X() + screen.Y() * screen.Y());
							directionX = screen.X() / length;
							directionY = screen.Y() / length;
						}
						const float ax = width * directionY;
						const float ay = width * -directionX;
						const float bx = height * directionX;
						const float by = height * directionY;
						SlVec quadColour = (SlVec(element.m_colour) * colour) * alpha;
						quadColour = SlSimdMath::SplatW(quadColour) * quadColour;
						float size = m_state.m_aspectRatio * element.m_aspectRatio;
						if (m_state.m_stretchAspect != 0)
						{
							size *= aspect;
						}
						const float xs[4] = { bx - ax, ax + bx, -ax - bx, ax - bx };
						const float ys[4] = { by - ay, ay + by, -ay - by, ay - by };
						for (unsigned int corner = 0; corner < 4; ++corner)
						{
							vertex[corner].x = xs[corner] * size + centreX;
							vertex[corner].y = ys[corner] + centreY;
							vertex[corner].z = 0.0f;
							vertex[corner].r = quadColour.X();
							vertex[corner].g = quadColour.Y();
							vertex[corner].b = quadColour.Z();
							vertex[corner].a = 1.0f;
							vertex[corner].u = (corner & 1) != 0 ? element.m_uSize + element.m_u : element.m_u;
							vertex[corner].v = (corner & 2) != 0 ? element.m_vSize + element.m_v : element.m_v;
						}
						index[0] = static_cast<unsigned short>(base + 1);
						index[1] = static_cast<unsigned short>(base);
						index[2] = static_cast<unsigned short>(base + 2);
						index[3] = static_cast<unsigned short>(base + 1);
						index[4] = static_cast<unsigned short>(base + 2);
						index[5] = static_cast<unsigned short>(base + 3);
						vertex += 4;
						index += 6;
						base += 4;
						++quads;
					}
					vertexStream->m_platform.Unlock(context);
					indexStream->m_platform.Unlock(context);
					primitive->SetDrawRange(0, 0, quads * 4, 0, quads * 6);
					if (quads != 0)
					{
						const SlResPtr<SlSampler> sampler = primitive->m_material->GetSampler(context, 0);
						if (sampler.Get() != 0)
						{
							SlResPtr<SlTexture> texture;
							if (m_texture.Get() == 0)
							{
								const unsigned int hash = SlStringIdHash<38>::Calc("missingtexture.missingtexture.texture", kFnvOffsetBasis);
								texture = SlResourceDatabase::FindResourceByHash<SlTexture>(hash, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
							}
							else
							{
								texture = m_texture;
							}
							sampler->SetTexture(context, texture);
						}
						SlDisplay::BeginScene(context, 0);
						SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
						SlRenderer::PushViewport(context, m_viewport);
						SlSimdMath::SlMatrixStack::PushMatrix();
						SlSimdMath::SlMatrixStack::OrthoLH(-1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
						SlSimdMath::SlMatrix4 projection;
						SlSimdMath::SlMatrixStack::GetMatrix(&projection);
						SlSimdMath::SlMatrixStack::PopMatrix();
						SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
						SlModelLibrary::SetViewMatrix(context, g_SlMatrix4_Identity);
						SlModelLibrary::SetProjectionMatrix(context, projection);
						SlConstantBuffer* buffer = primitive->m_material->m_pConstantBuffers[0];
						if (buffer != 0)
						{
							float* const constants = buffer->Lock(context);
							if (constants != 0)
							{
								SlMatrix4_StoreTransposed(constants, context.m_worldViewProjection);
							}
						}
						buffer = primitive->m_material->m_pConstantBuffers[0];
						if (buffer != 0)
						{
							buffer->Unlock();
						}
						primitive->Draw(context);
						SlRenderer::PopViewport(context);
						SlDisplay::EndScene(context, 0);
					}
				}
			}
		}
	}
	m_bufferIndex ^= 1;
	m_visibility = 0.0f;
}

// the texture is looked up again when the description names another one
void SlSceneTask_LensFlare::SetState(SlRenderContext&, const SlLensFlareState& state)
{
	if (state.m_textureHash != m_state.m_textureHash)
	{
		m_texture = SlResPtr<SlTexture>();
	}
	if (m_texture.Get() == 0 && state.m_textureHash != 0)
	{
		m_texture = SlResourceDatabase::FindResourceByHash<SlTexture>(state.m_textureHash, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	}
	m_state.Copy(state);
}

// 0x00533630
void SeInstanceLensFlareNode::OnUpdatedWorldMatrix()
{
	SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::UpdateMatrix_Task, 0, 0);
}

// the window's task gets the current target, camera and state
void SeInstanceLensFlareNode::RefreshTask_Task(SlRenderContext& context, void* data)
{
	SeWindowNode* window = static_cast<SeWindowNode*>(data);
	if (window != 0)
	{
		SlLensFlareData* const data = m_pFlareData;
		if (data != 0)
		{
			SeWindowNode* key = window;
			const SlLensFlareData::iterator it = data->find(key);
			if (it != data->end())
			{
				const SlSceneRef<SlSceneTask_LensFlare> task = it->second;
				if (task.Get() != 0)
				{
					SlResPtr<SlTexture> target = window->GetTargetTexture(context);
					if (window->GetLastTask().Get() != 0)
					{
						target = window->GetLastTask()->m_renderTarget.m_colour[0].m_texture;
					}
					task->SetSceneCamera(window->m_bRenderDeferred != 0 ? window->m_screenCamera : window->m_camera);
					task->SetState(context, GetDefinitionPtr<SeDefinitionLensFlareNode*>()->m_state);
					task->SetTarget(context, target);
					_InterlockedAnd(reinterpret_cast<volatile long*>(&m_flareFlags), ~kFlareFlag_Rebuild);
				}
			}
		}
		SeNodeRelease::Release(window);
	}
}

// Not in the original: the height of the view the flares' OccluderMaxPixels is taken to be for, the game's default
// resolution's (1280 x 720)
static const float kSlLensFlare_ReferenceHeight = 720.0f;

// a camera-facing quad of the definition's query size at the flare's position,
// inside this window's task's occlusion query; the samples that passed, against those expected,
// are the task's visibility. Without g_SlLensFlareWaitForQuery the result read is the newest answer back, and the
// quad is drawn in a new query only once the last one has answered (PollOcclusion; not as in the original).
// Not in the original: the original compared the samples themselves, so the flare was brighter and larger the more pixels
// the view had. Here the share of the quad seen is taken of its area in a view kSlLensFlare_ReferenceHeight high, so
// every resolution and split screen view shows the same flare.
void SeInstanceLensFlareNode::TestOcclusion(SlRenderContext& context, const SlSimdMath::SlMatrix4& world)
{
	if (GetDefinitionPtr() == 0)
	{
		return;
	}
	SeDefinitionLensFlareNode* const definition = static_cast<SeDefinitionLensFlareNode*>(m_pDefinition.Get());
	SlLensFlareData* const data = m_pFlareData;
	SeWindowNode* const window = context.m_pWindow;
	if (data == 0 || window == 0)
	{
		return;
	}
	const SlLensFlareData::iterator found = data->find(window);
	if (found == data->end() || found->second.Get() == 0)
	{
		return;
	}
	SlSceneTask_LensFlare* const task = found->second.Get();
	unsigned int samples = 0xFFFFFFFF;
	int issue = 1;
	// not in the original: the quad on the view. It faces the camera, so it is a rectangle there: its centre and half its
	// size (in clip units, -1 to 1 across the view)
	const SlSimdMath::SlVec at(world.row[3]);
	const SlSimdMath::SlVec clip = SlSimdMath::SlVec(context.m_viewProjection.row[3]) + SlSimdMath::SlVec(context.m_viewProjection.row[2]) * SlSimdMath::SplatZ(at) +
		(SlSimdMath::SlVec(context.m_viewProjection.row[1]) * SlSimdMath::SplatY(at) + SlSimdMath::SlVec(context.m_viewProjection.row[0]) * SlSimdMath::SplatX(at));
	const float depth = SlSimdMath::SplatW(clip).X();
	const float scale = depth > 0.0f ? definition->m_occluderSize / depth : 0.0f;
	const float halfWidth = scale * context.m_projection.row[0].X();
	const float halfHeight = scale * context.m_projection.row[1].Y();
	if (g_SlLensFlareWaitForQuery == 0)
	{
		++SeTickRate::g_statFlareTests;
		issue = task->PollOcclusion(context);
		samples = task->m_lastSamples;
	}
	if (issue != 0)
	{
		if (depth > 0.0f)
		{
			// the pixels whose centres (whole coordinates in Direct3D 9) it covers, off the view's edges too
			const float viewWidth = task->m_viewport.m_width * 0.5f;
			const float viewHeight = task->m_viewport.m_height * 0.5f;
			const float x = clip.X() / depth + 1.0f;
			const float y = 1.0f - SlSimdMath::SplatY(clip).X() / depth;
			task->m_queryPixels = (ceilf((x + halfWidth) * viewWidth) - ceilf((x - halfWidth) * viewWidth)) *
				(ceilf((y + halfHeight) * viewHeight) - ceilf((y - halfHeight) * viewHeight));
		}
		else
		{
			task->m_queryPixels = 0.0f;
		}
		task->BeginOcclusionQuery(context);
		SlSimdMath::SlMatrix4 placed;
		placed.row[0] = g_SlMatrix4_Identity.row[0];
		placed.row[1] = g_SlMatrix4_Identity.row[1];
		placed.row[2] = g_SlMatrix4_Identity.row[2];
		placed.row[3] = world.row[3];
		SlModelLibrary::SetWorldMatrix(context, placed);
		SlRenderState state;
		state.SetDepthWriteEnable(0, 0);
		state.SetColourWriteMask(0, 0);
		SlRenderStateManager::PushState(context, state, 1);
		const __m128 up = SlSimdMath::SlVec(context.m_inverseView.row[1]).m;
		const __m128 side = SlSimdMath::SlVec(context.m_inverseView.row[0]).m;
		const __m128 size = _mm_set1_ps(definition->m_occluderSize);
		const __m128 sum = _mm_add_ps(side, up);
		__m128 corners[4];
		corners[0] = _mm_mul_ps(size, _mm_sub_ps(up, side));
		corners[1] = _mm_mul_ps(sum, size);
		corners[2] = _mm_mul_ps(_mm_sub_ps(SlSimdMath::SlVec(g_SlVector4_Zero).m, sum), size);
		corners[3] = _mm_mul_ps(_mm_sub_ps(side, up), size);
		{
			SlTempPrimitiveCreationParams params;
			params.m_vertexCount = 4;
			params.m_indexCount = 6;
			params.m_material = SeWindowManager::m_pMaterial;
			params.m_declaration = SeWindowManager::m_pVertexDeclaration;
			SlTempPrimitive primitive;
			primitive.Create(context, params);
			struct Vertex
			{
				float x;
				float y;
				float z;
				unsigned int colour;
			};
			Vertex* vertices;
			unsigned short* indices;
			primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
			const unsigned int colours[4] = { 0xFF0000FF, 0xFF00FF00, 0xFFFF0000, 0xFFFFFFFF };
			for (unsigned int i = 0; i < 4; ++i)
			{
				vertices[i].x = corners[i].m128_f32[0];
				vertices[i].y = corners[i].m128_f32[1];
				vertices[i].z = corners[i].m128_f32[2];
				vertices[i].colour = colours[i];
			}
			indices[0] = 0;
			indices[1] = 2;
			indices[2] = 1;
			indices[3] = 1;
			indices[4] = 2;
			indices[5] = 3;
			primitive.m_platform.End(context);
			SlRenderStateManager::PopState(context, 1);
			task->EndOcclusionQuery(context);
			task->m_queryInFlight = 1;
			if (g_SlLensFlareWaitForQuery != 0)
			{
				samples = task->GetOcclusionResult(context, 1);
				task->m_queryInFlight = 0;
				task->m_visibleShare = SlLensFlare_VisibleShare(samples, task->m_queryPixels);
			}
			SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
		}
	}
	definition->m_lastVisibleSamples = samples;
	const float expected = static_cast<float>(definition->m_occluderMaxPixels);
	const float side = halfHeight * kSlLensFlare_ReferenceHeight;
	const float visible = task->m_visibleShare * side * side;
	task->m_visibility = visible < expected ? visible / expected : 1.0f;
	// not in the original: the flare is drawn where it is tested. The original gave a window's task the node's position only
	// when the node's matrix was next updated (UpdateMatrix_Task), which for a still flare is some way into the race or
	// never; until then the flare was drawn along the light's direction, away from the sun, its rings faint or off the view
	SlSimdMath::SetW(at, ::g_SlVector4_One).Store(task->m_fixedPosition);
	task->m_hasFixedPosition = 1;
}

// the last reference to the task is gone: its buffers and texture go, the shared material forgets it
void SlSceneTask_LensFlare::OnRefCount0()
{
	if (g_pSlLensFlareResources == 0)
	{
		g_pSlLensFlareResources = new SlLensFlareResources;
	}
	SlRenderer::AddRenderTask(g_pSlLensFlareResources, &SlLensFlareResources::SetMissingTexture_Task, 0, 0);
	m_primitives[0] = SlResPtr<SlPrimitive>();
	m_primitives[1] = SlResPtr<SlPrimitive>();
	m_texture = SlResPtr<SlTexture>();
}

void SeInstanceLensFlareNode::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4& world, unsigned int)
{
	TestOcclusion(context, world);
}

int SlSceneTask_LensFlare::Id() const
{
	return SlSceneTask_LensFlare::ClassId();
}

// its own id or the camera task id its base answers to
int SlSceneTask_LensFlare::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneTask_LensFlare::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

SlSceneTask_LensFlare::SlSceneTask_LensFlare()
	: m_pQuery(0), m_queryInFlight(0), m_hasFixedPosition(0), m_fixedPosition(SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f)), m_visibility(1.0f), m_lastSamples(0), m_queryPixels(0.0f), m_visibleShare(0.0f)
{
	SlRenderDevice_AddListener<SlLensFlareDeviceListener>(this, this);
	const char* const name = "SlSceneTask_LensFlare";
	SlStringT<char>::IntAssign(m_name, name, SlStringT<char>::IntGetLength(name));
}

SlSceneTask_LensFlare::~SlSceneTask_LensFlare()
{
	SlRenderDevice_RemoveListener(this);
}

SlSceneRef<SlSceneTask_LensFlare> SlSceneTask_LensFlare::Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneTask_LensFlare), 16);
	return SlSceneRef<SlSceneTask_LensFlare>(new (memory) SlSceneTask_LensFlare);
}

// first use: position, colour and texture coordinate, and the material without depth or culling
// state of its own; later uses only put the default texture back
void SlLensFlareResources::Create_Task(SlRenderContext& context, void* unused)
{
	if (m_declaration.Get() == 0)
	{
		m_declaration = SlVertexDeclaration_Create();
		SlVertexElement* const elements = m_declaration->SetNumElements(context, 3);
		elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
		elements[1].Set(0, 12, SlVertexElementType_Float, 4, SlVertexElementUsage_Colour);
		elements[2].Set(0, 28, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
		m_declaration->Create(context);
	}
	if (m_material.Get() == 0)
	{
		m_material = SlMaterial2_Allocate();
		m_material->Instance(context, SlStringIdHash<19>::Calc("simpletex.material", kFnvOffsetBasis));
		SlRenderState* const state = m_material->m_stateCount != 0 ? m_material->m_pStates : 0;
		state->m_masks[0] |= SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullEnable;
		state->m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
		state->m_bits2.m_blendEnable = 0;
		state->m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
		state->m_bits2.m_srcBlend = 0;
		state->m_bits.m_destBlend = SlBlendFactor_One;
		state->m_bits2.m_destBlend = 0;
		state->m_bits.m_depthEnable = 0;
		state->m_bits2.m_depthEnable = 0;
		state->m_bits.m_depthWriteEnable = 0;
		state->m_bits2.m_depthWriteEnable = 0;
		state->m_bits.m_cullEnable = 0;
		state->m_bits2.m_cullEnable = 0;
	}
	else
	{
		SetDefaultTexture_Task(context, unused);
	}
}

// Not in the original: held by the render thread while it changes a flare's map of tasks, and by the main thread while
// it looks one up (OnRender). Only the render thread changes the maps, so it reads them without.
static SlMutex g_SeLensFlare_mapLock;

// the window goes: its task leaves the window's task list and its occlusion query is released
void SeInstanceLensFlareNode::RemoveWindow_Task(SlRenderContext&, void* data)
{
	SeWindowNode* window = static_cast<SeWindowNode*>(data);
	SeWindowNode* key = window;
	if (window != 0)
	{
		SlSceneTaskList* const list = window->m_bRenderDeferred != 0 ? window->m_pTaskList : window->m_pBaseTaskList;
		SlLensFlareData* const data = m_pFlareData;
		if (data != 0)
		{
			const SlLensFlareData::iterator it = data->find(key);
			if (it != data->end())
			{
				SlSceneRef<SlSceneTask_LensFlare>& task = it->second;
				list->Remove(SlSceneRef<SlSceneTask>(task));
				if (task->m_pQuery != 0)
				{
					task->m_pQuery->Release();
					task->m_pQuery = 0;
				}
				task = SlSceneRef<SlSceneTask_LensFlare>();
				const SlMutexLock lock(g_SeLensFlare_mapLock);
				m_pFlareData->erase(key);
			}
		}
		SeNodeRelease::Release(window);
	}
}

// Renders to the target over all of it, from two dynamic primitives filled in turn: 0x40 vertices,
// 0x60 indices.
void SlSceneTask_LensFlare::Init(SlRenderContext& context, const SlResPtr<SlTexture>& target)
{
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_colour[0].m_flags = 0;
	const unsigned int height = target->m_height;
	const unsigned int width = target->m_width;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
	if (g_pSlLensFlareResources == 0)
	{
		g_pSlLensFlareResources = new SlLensFlareResources;
	}
	g_pSlLensFlareResources->Create_Task(context, 0);
	if (g_pSlLensFlareResources == 0)
	{
		g_pSlLensFlareResources = new SlLensFlareResources;
	}
	const SlResPtr<SlVertexDeclaration> declaration = g_pSlLensFlareResources->m_declaration;
	if (g_pSlLensFlareResources == 0)
	{
		g_pSlLensFlareResources = new SlLensFlareResources;
	}
	const SlResPtr<SlMaterial2> material = g_pSlLensFlareResources->m_material;
	SlResPtr<SlVertexStream> vertices;
	SlResPtr<SlIndexStream> indices;
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 64;
	vertexParams.stride = declaration->GetStreamStride(0);
	vertexParams.noOverwrite = 1;
	vertices = SlVertexStream_Create();
	vertices->Create(context, &vertexParams);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 96;
	indexParams.noOverwrite = 1;
	indices = SlIndexStream_Create();
	indices->Create(context, &indexParams);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = material;
	params.m_declaration = declaration;
	params.m_indices = SlResPtr<SlIndexStream>(indices);
	params.m_streams[0] = SlResPtr<SlVertexStream>(vertices);
	m_primitives[0] = SlPrimitive_Create();
	m_primitives[0]->Create(context, &params);
	vertices = SlVertexStream_Create();
	vertices->Create(context, &vertexParams);
	indices = SlIndexStream_Create();
	indices->Create(context, &indexParams);
	params.m_indices = SlResPtr<SlIndexStream>(indices);
	params.m_streams[0] = SlResPtr<SlVertexStream>(vertices);
	m_primitives[1] = SlPrimitive_Create();
	m_primitives[1]->Create(context, &params);
	m_bufferIndex = 0;
}

int SeInstanceLensFlareNode::OnCreate()
{
	SeInstanceTransformNode::OnCreate();
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	if (m_pFlareData == 0)
	{
		m_pFlareData = new SlLensFlareData;
	}
	return 1;
}

// every window loses its task on the render thread, then the scene entity goes
int SeInstanceLensFlareNode::OnScheduledForDeletion()
{
	SeWindowManager* const manager = SeWindowManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->begin(); node != SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->end(); ++node)
	{
		SeWindowNode* const window = static_cast<SeWindowNode*>(node->second);
		if (window != 0 && window->DerivesFrom(SeWindowNode::m_SE_RTTI) != 0)
		{
			window->m_refCount.Increment();
			SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::RemoveWindow_Task, window, 0);
		}
	}
	--SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
	SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::ReleaseSceneTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// the window gets its task
void SeInstanceLensFlareNode::CreateTask_Task(SlRenderContext& context, void* data)
{
	SeWindowNode* window = static_cast<SeWindowNode*>(data);
	SeWindowNode* key = window;
	if (window != 0)
	{
		if (m_pFlareData != 0 && m_pFlareData->find(key) == m_pFlareData->end())
		{
			SlResPtr<SlTexture> target = window->GetTargetTexture(context);
			if (window->GetLastTask().Get() != 0)
			{
				target = window->GetLastTask()->m_renderTarget.m_colour[0].m_texture;
			}
			SlSceneRef<SlSceneTask_LensFlare> task;
			const SlResPtr<SlTexture> depth = window->GetDepthTexture(context);
			task = SlSceneTask_LensFlare::Create();
			SlStringT<char> name;
			name.Sprintf("%s_%i", GetName(), g_SlLensFlareTaskNumber);
			task->m_textureName = name.AsChar();
			task->Init(context, target);
			if (task->m_pQuery == 0)
			{
				context.m_pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &task->m_pQuery);
			}
			{
				const SlMutexLock lock(g_SeLensFlare_mapLock);
				(*m_pFlareData)[key] = task;
			}
			const SlSceneRef<SlSceneTask> before = window->m_bRenderDeferred != 0 ? window->m_screenFlareBeforeTask : window->m_flareBeforeTask;
			window->AddDeferredRenderTaskAfter(context, SlSceneRef<SlSceneTask>(task), before);
			task->SetSceneCamera(window->m_bRenderDeferred != 0 ? window->m_screenCamera : window->m_camera);
			task->SetState(context, GetDefinitionPtr<SeDefinitionLensFlareNode*>()->m_state);
			task->SetTarget(context, target);
			_InterlockedAnd(reinterpret_cast<volatile long*>(&m_flareFlags), ~kFlareFlag_Rebuild);
		}
		SeNodeRelease::Release(window);
	}
}

// The flare does its work when rendered, not on update.
void SeInstanceLensFlareNode::OnUpdate()
{
}

// 0x00536010
// a window that shows the flare and has no task gets one; a dirty flare refreshes this window's
void SeInstanceLensFlareNode::OnRender()
{
	SeWindowNode* const active = SeWindowManager::ms_pActiveWindow;
	if (active != 0)
	{
		const SePtr<SeWindowNode> window(active);
		if (m_pFlareData == 0)
		{
			m_pFlareData = new SlLensFlareData;
		}
		SlLensFlareData* const data = m_pFlareData;
		SeWindowNode* key = active;
		bool hasTask = true;
		if (data != 0 && (m_flareFlags & active->m_renderMask & 0xFFFF) != 0)
		{
			const SlMutexLock lock(g_SeLensFlare_mapLock);
			hasTask = data->find(key) != data->end();
		}
		if (!hasTask)
		{
			active->m_refCount.Increment();
			SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::CreateTask_Task, active, 0);
		}
		SeWindowNode* const current = SeWindowManager::ms_pActiveWindow;
		if (m_flareBits.rebuild != 0)
		{
			const SePtr<SeWindowNode> keep(current);
			current->m_refCount.Increment();
			SlRenderer::AddRenderTask(this, &SeInstanceLensFlareNode::RefreshTask_Task, current, 0);
		}
	}
}

void SeInstanceLensFlareNode::OnDelete()
{
	SeInstanceTransformNode::OnDelete();
	if (m_pFlareData != 0)
	{
		delete m_pFlareData;
		m_pFlareData = 0;
	}
}

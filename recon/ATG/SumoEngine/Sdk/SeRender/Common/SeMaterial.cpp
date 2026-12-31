#include "SeMaterial.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlRenderState.h"
#include "SeTexture.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeMaterialShaders.h"
#include "SlRender/Common/SlRenderAllocator.h"

class SeMenu;

void SeDefinitionMaterialNode_OnScheduledForDeleteRuntimeMaterialTask(SlRenderContext&, void* data);  // 0x0053EAC0

SePtr<SeDefinitionMaterialNode> SeMaterialManager::m_pDebugTextureMaterialDef;  // 0x00BC40BC  "SeDebugMaterial"
SePtr<SeDefinitionMaterialNode> SeMaterialManager::m_pDebug_PosColMaterialDef;  // 0x00BC40C4  "SeDebug_PosColMaterial"

// the time command's payload: one SSE vector (16-byte aligned, so the command block is 0x30)
struct __declspec(align(16)) SeMaterialManagerTimePayload
{
	SlSimdMath::SlVector4 m_time;
};

SeMaterialManager* SeMaterialManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A38C

int SeMaterialManager::OnReset()
{
	m_elapsedTime = 0.0f;       // the material time
	m_debugUpdate = 0;
	return 1;
}

SeMaterialManager::SeMaterialManager()
{
	m_elapsedTime = 0.0f;
	m_debugUpdate = 0;
}

void SeMaterialManager::RenderThreadUpdate(SlRenderContext&, void* payload)
{
	m_renderTime = static_cast<const SeMaterialManagerTimePayload*>(payload)->m_time;
}

void SeMaterialManager::RenderThreadSetFrameTime(SlRenderContext&, void* payload)
{
	SlSimdMath::SlVec::Splat(*static_cast<const float*>(payload)).Store(m_renderTime);
}

// Not in the original: the material time at the last two ticks. Doubles: a tick's step is lost in a float
// after some hours.
namespace
{
	double g_SeMaterial_PrevTime = 0.0;
	double g_SeMaterial_Time = 0.0;
	unsigned int g_SeMaterial_Tick = 0;  // the last of them
}

void SeMaterialManager_InterpolateRenderFrame(float alpha)
{
	SeMaterialManager* const manager = SeMaterialManager::ms_pSE_RTTI_SINGLETON;
	if (manager == 0)
	{
		return;
	}
	// (one that did not update in the last tick stands still)
	float time = g_SeMaterial_Tick == SeTickRate::g_simTick ?
		static_cast<float>(g_SeMaterial_PrevTime + (g_SeMaterial_Time - g_SeMaterial_PrevTime) * static_cast<double>(alpha)) : manager->m_elapsedTime;
	SlRenderer::AddRenderTask(manager, &SeMaterialManager::RenderThreadSetFrameTime, &time, sizeof(time));
}

void SeDefinitionMaterialNode_OnScheduledForDeleteRuntimeMaterialTask(SlRenderContext&, void* data)
{
	SlMaterial2* const material = static_cast<SlMaterial2*>(data);
	if (material != 0 && InterlockedDecrement(&material->m_refCount) == 0)  // (the original tested the pointer last)
	{
		material->~SlMaterial2();
		g_SlRenderAllocator.Free(material);
	}
}

void SeMaterialManager::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &SeMaterialManager::OnDeleteObjects_RT_Task, 0, 0);
}

void SeMaterialManager::OnClose()
{
}

int SeMaterialManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	return 1;
}

void SeMaterialManager::OnUpdate()
{
	// Not in the original: the time moves at every tick, and each display frame
	// shows it between the last two (SeMaterialManager_InterpolateRenderFrame). Set elsewhere (OnReset): from there.
	if (static_cast<float>(g_SeMaterial_Time) != m_elapsedTime)
	{
		g_SeMaterial_Time = m_elapsedTime;
	}
	g_SeMaterial_PrevTime = g_SeMaterial_Time;
	g_SeMaterial_Time += (m_debugUpdate & 1) != 0 ? SeClockManager::ms_pSE_RTTI_SINGLETON->m_time : SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	g_SeMaterial_Tick = SeTickRate::g_simTick;
	m_elapsedTime = static_cast<float>(g_SeMaterial_Time);
	if (SeTickRate::g_tickLoop != 0)
	{
		return;  // the frames give the render thread its time
	}
	SeMaterialManagerTimePayload* const payload = SeQueueMemberRenderCommand<SeMaterialManager, SeMaterialManagerTimePayload>(this, &SeMaterialManager::RenderThreadUpdate);
	SlSimdMath::SlVec::Splat(m_elapsedTime).Store(payload->m_time);
	RenderCommand_Submit(payload);
}

SeDefinitionMaterialNode::SeDefinitionMaterialNode()
{
}

SE_RTTI* SeDefinitionMaterialNode::GetSE_RTTI() const  // 0x0053EBB0
{
	return &SeDefinitionMaterialNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionMaterialNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionMaterialNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionMaterialNode::GetManager() const  // 0x0053EBC0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionMaterialNode::GetManagerListVisible()  // 0x0053EBE0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionMaterialNode::GetMetaFileSerialise() const  // 0x0053EBF0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionMaterialNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0053EC00
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionMaterialNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// Scheduled for deletion, the material lets go of its reference on the render thread, which may
// still be drawing with it.
int SeDefinitionMaterialNode::OnScheduledForDeletion()
{
	SlMaterial2* const material = m_material.Get();
	if (material != 0)
	{
		InterlockedIncrement(&material->m_refCount);
		SlRenderer::QueueFunctionTask(&SeDefinitionMaterialNode_OnScheduledForDeleteRuntimeMaterialTask, material, 0);
	}
	m_material = SlResPtr<SlMaterial2>();
	return SeDefinitionNode::OnScheduledForDeletion();
}

// A render state for the material's first pass, set on the render thread (the task holds a copy).
void SeDefinitionMaterialNode::SetBasicState(const SlRenderState& state)
{
	SlRenderer::AddRenderTask(this, &SeDefinitionMaterialNode::RenderThreadSetBasicState, &state, sizeof(state));
}

int SeMaterialManager::OnCreateObjects()
{
	m_pDebugTextureMaterialDef = SeCreateNode<SeDefinitionMaterialNode>();
	m_pDebugTextureMaterialDef.Get()->SetUidName("SeDebugMaterial", 1);
	m_pDebugTextureMaterialDef->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);   // made at run time (not from a file)
	m_pDebug_PosColMaterialDef = SeCreateNode<SeDefinitionMaterialNode>();
	m_pDebug_PosColMaterialDef.Get()->SetUidName("SeDebug_PosColMaterial", 1);
	m_pDebug_PosColMaterialDef->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);   // made at run time (not from a file)
	SlRenderer::QueueFunctionTask(&SeMaterialManager::OnCreateObjects_RT_Task, 0, 0);
	return 1;
}

SePtr<SeDefinitionMaterialNode> SeMaterialManager::CreateRuntimeMaterial(void* data, int size)
{
	SePtr<SeDefinitionMaterialNode> material(SeCreateNode<SeDefinitionMaterialNode>());
	material->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	SlRenderer::AddRenderTask(material.Get(), &SeDefinitionMaterialNode::OnCreateRuntimeMaterialTask, data,
		static_cast<unsigned int>(size));
	return material;
}

SeDefinitionMaterialNode::~SeDefinitionMaterialNode()
{
}

// the material the definition hands out, set on the render thread by its makers
// (the material manager, decal definitions, the SumoTool renderer)
void SeDefinitionMaterialNode::SetMaterial(SlResPtr<SlMaterial2> material)
{
	m_material = material;
}

void SeDefinitionMaterialNode::RenderThreadSetBasicState(SlRenderContext&, void* data)
{
	SlMaterial2* const material = m_material.Get();
	if (material != 0 && material->m_stateCount > 0)
	{
		material->m_pStates->Set(*static_cast<const SlRenderState*>(data));
	}
}

// Render thread, CreateRuntimeMaterial's task: the data starts with the texture node to draw. The
// material is a new instance of "sesimpletex.material" with that texture, alpha blended (source
// alpha over inverse source alpha, alpha one / one), colour writes on and no culling, sampled
// linearly with linear mips; the definition keeps it and the same render state.
void SeDefinitionMaterialNode::OnCreateRuntimeMaterialTask(SlRenderContext& context, void* data)
{
	const SlResPtr<SlTexture> texture = (*static_cast<SeDefinitionTextureNode* const*>(data))->GetTexture();

	SlSamplerState sampler;
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetMaxAnisotropy(0);

	SlRenderState state;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_blendOp = SlBlendOp_Add;
	state.m_bits2.m_blendOp = 0;
	state.m_bits.m_srcBlendAlpha = SlBlendFactor_One;
	state.m_bits2.m_srcBlendAlpha = 0;
	state.m_bits.m_destBlendAlpha = SlBlendFactor_One;
	state.m_bits2.m_destBlendAlpha = 0;
	state.m_bits.m_blendOpAlpha = SlBlendOp_Add;
	state.m_bits2.m_blendOpAlpha = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_colourWriteMask = 0xF;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_masks[1] = SlRenderStateMask1_ColourWriteMask;
	state.m_masks[0] = SlRenderStateMask0_BlendSeparate | SlRenderStateMask0_CullEnable;

	const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		SlStringIdHash<21>::Calc("sesimpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	const SlResPtr<SlMaterial2> material = SlMaterial2_Allocate();
	material->Instance(context, source);
	SetMaterial(material);
	if (material->m_stateCount != 0)
	{
		material->m_pStates[0].Set(state);
	}
	if (material->m_stateCount != 0)
	{
		material->m_pStates[0].Set(state);
	}
	material->SetSamplerState(context, 0, sampler);
	material->SetTexture(context, 0, &texture);
	SetBasicState(state);
}

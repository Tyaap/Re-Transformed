#include "SlRender/Common/SlConstantBuffer.h"
#include "SlSceneGBufferTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SlModelInstanceData.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlResPtr.h"
#include "SlMotionVectors.h"
#include "SlRayTracedLighting.h"
#include "SlScreenShine.h"
#include "SlUpscaling.h"
#include "SlSceneModel.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneTask.h"
#include "SlSceneManager.h"
#include "SlSceneSortList.h"
#include "SlSceneSphereTree.h"
#include "SlModel/Common/SlCamera.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneThreading.h"
#include "SlSceneAllocator.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlCore/Common/SlDebug.h"
#include "SlSceneDeferredShadingTask.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include <new>
#include <string.h>
#include <malloc.h>

// The deferred G-buffer task's targets: the four buffers (also the task's four colour targets), the
// depth and the viewport and scissor over the first buffer.

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;

	const unsigned int kMaxInstances = 512;
	const unsigned int kInstanceRecordSize = 272;

	// what a model's instance is drawn with
	static_assert(sizeof(SlModelInstanceData) == kInstanceRecordSize, "layout of SlModelInstanceData");
}

// The colour planes of the targets the clear asks for (four bits each) cleared to a colour by
// drawing the clear material over them (the depth too when there is a fourth buffer).
void SlSceneGBufferTask::ClearGBuffer(SlRenderContext& context, const float* colour, unsigned int targets)
{
	// the clear colour as the shader takes it (blue, green, red, alpha)
	const float clear[4] = { colour[2], colour[1], colour[0], colour[3] };
	SlRenderState state;
	state.m_bits.m_colourWriteMask = targets;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_colourWriteMask1 = 0xF;
	state.m_bits2.m_colourWriteMask1 = 0;
	state.m_bits.m_colourWriteMask2 = 0xF;
	state.m_bits2.m_colourWriteMask2 = 0;
	state.m_bits.m_colourWriteMask3 = m_buffer3.Get() != 0 ? 0xF : 0;
	state.m_bits2.m_colourWriteMask3 = 0;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[1] = SlRenderStateMask1_ColourWriteMasks;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable;
	SlRenderStateManager::PushState(context, state, 1);
	float* const constants = m_clearMaterial.Get()->LockConstants(context, 0);
	constants[0] = clear[0];
	constants[1] = clear[1];
	constants[2] = clear[2];
	constants[3] = clear[3];
	m_clearMaterial.Get()->UnlockConstants(0);
	m_clearMaterial.Get()->Set(context, 0, 0);
	m_quad->Draw(context);
	m_clearMaterial.Get()->Unset(context);
	SlRenderStateManager::PopState(context, 1);
}

// The first three buffers and all the task's targets given up, when the window lets go of its deferred
// targets.
void SlSceneGBufferTask::ReleaseRenderTargetsForResize()
{
	m_buffer0 = m_buffer1 = m_buffer2 = TexturePtr();
	m_renderTarget.m_colour[0].m_texture = TexturePtr();
	m_renderTarget.m_colour[1].m_texture = TexturePtr();
	m_renderTarget.m_colour[2].m_texture = TexturePtr();
	m_renderTarget.m_colour[3].m_texture = TexturePtr();
	m_renderTarget.m_depth = TexturePtr();
}

void SlSceneGBufferTask::SetTargets(SlRenderContext&, const TexturePtr& first, const TexturePtr& second, const TexturePtr& third, const TexturePtr& fourth,
	const TexturePtr& depth)
{
	m_buffer0 = first;
	m_buffer1 = second;
	m_buffer2 = third;
	m_buffer3 = fourth;
	m_renderTarget.m_colour[0].m_texture = m_buffer0;
	m_renderTarget.m_colour[1].m_texture = m_buffer1;
	m_renderTarget.m_colour[2].m_texture = m_buffer2;
	m_renderTarget.m_colour[3].m_texture = m_buffer3;
	m_renderTarget.m_depth = depth;
	const unsigned int width = m_buffer0->m_width;
	const unsigned int height = m_buffer0->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

// The g-buffer pass: the buffers cleared (the depth by the hardware, the colours by the clear
// material), the camera set, the visible models gathered into the task's sort list and drawn.
void SlSceneGBufferTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	m_pSceneManager = manager;
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRayTracedLighting::BeginScene(context, *this);  // not in the original
	SlScreenShine::BeginScene(context, *this);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderTargetClear clear = m_clear;
	clear.m_flags &= ~kClear_ColourMask;
	SlRenderer_Platform::ClearRenderTarget(context, clear);
	ClearGBuffer(context, &clear.m_colour[0], m_clear.m_flags & kClear_ColourMask);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	// not in the original: every pass from here to the tone mapping is drawn with the same jitter
	SlUpscaling::BeginView(m_viewport.m_width, m_viewport.m_height, m_outputWidth, m_outputHeight);
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlScreenShine::SetView(context, *this);  // not in the original
	m_pSceneManager->SetCullMatrix(&context.m_vpFrustum);
	m_pSceneManager->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum,
		this);
	SlSceneSortList* const list = m_pSortList;
	m_pSceneManager->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, m_modelMask, m_gatherFlags, list);
	SlSceneThreading::GetInstance().ProcessTask(context, this, list, 0);
	SlMotionVectors::SetScene(this);  // not from the original game
	SlRayTracedLighting::SetScene(*this);  // not from the original game
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// The sorted models drawn: runs of instances of one model batched into instance records and
// drawn together; other renderables draw themselves.
void SlSceneGBufferTask::ThreadProcess(SlRenderContext& context, SlSceneSortList* list, unsigned int)
{
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	if (list->m_count == 0)
	{
		return;
	}
	if (list->m_capacity <= list->m_count)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h", 154);
		SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
	}
	list->m_platform.Sort();
	// (both work arrays are taken from the stack once the list is known not to be empty)
	SlModelInstanceData* const records = static_cast<SlModelInstanceData*>(_alloca(kMaxInstances * sizeof(SlModelInstanceData)));
	SlSceneEntity** const instances = static_cast<SlSceneEntity**>(_alloca(kMaxInstances * sizeof(SlSceneEntity*)));
	unsigned int next = 0;
	while (next < list->m_count)
	{
		const SlSceneSortEntry* entry = &list->m_pEntries[list->m_pIndices[next]];
		SlSceneEntity* const renderable = entry->m_pEntity;
		if (renderable->Is(SlSceneModel::ClassId()) == 0 || renderable->NeedsProcess() != 0)
		{
			renderable->Process(context, m_renderMode, entry->m_data, m_modelMask);
			++next;
			continue;
		}
		const unsigned int keyHigh = entry->m_key[1];
		const unsigned int keyLow = entry->m_key[0];
		unsigned int count = 0;
		while (count < kMaxInstances)
		{
			instances[count++] = entry->m_pEntity;
			++next;
			if (next >= list->m_count)
			{
				break;
			}
			entry = &list->m_pEntries[list->m_pIndices[next]];
			if (entry->m_key[0] != keyLow || entry->m_key[1] != keyHigh)
			{
				break;
			}
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlSceneModel* const instance = static_cast<const SlSceneModel*>(instances[i]);
			SlModelInstanceData& record = records[i];
			SlSimdMath::CopyMatrix(record.m_matrix, instance->m_matrix);
			record.m_cull = static_cast<unsigned short>(instance->m_viewState);
			record.m_mask = instance->m_passFlags & m_modelMask;
			record.m_selectorWord = instance->m_lod;
		}
		const SlResPtr<SlModel> model = static_cast<SlSceneModel*>(instances[0])->GetModel();
		model->m_platform.RenderInstances(context, count, records, m_renderMode);
	}
}

// a scene task named "GBuffer"; Init makes its targets, state and sort list
SlSceneGBufferTask::SlSceneGBufferTask()
{
	m_128 = 0;
	m_outputWidth = 0;  // not from the original game
	m_outputHeight = 0;
	m_name = "GBufferTask";
	m_gatherFlags = 2;
	m_name = "GBuffer";
}

int SlSceneGBufferTask::Id() const  // 0x0063D7B0
{
	return ClassId();
}

int SlSceneGBufferTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneGBufferTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// the buffers, binding, material and quad dropped, and the sort list freed
void SlSceneGBufferTask::OnRefCount0()
{
	m_buffer0.Reset();
	m_buffer1.Reset();
	m_buffer2.Reset();
	m_buffer3.Reset();
	m_binding.Reset();
	m_clearMaterial.Reset();
	m_quad.Reset();
	SlSceneSortList* const list = m_pSortList;
	if (list != 0)
	{
		list->~SlSceneSortList();
		g_SlSceneAllocator.m_pFree(list);
	}
	m_pSortList = 0;
}

// The four buffers (as the task's colour targets) and the depth; the render state (depth on,
// all colour planes written), pass 3, the clear (colour and depth), the viewport and scissor;
// the clear material ("gbufferdepthclear" when there is a fourth buffer, else "gbufferclear")
// bound to the quad; and a sort list of 0x1000 entries.
void SlSceneGBufferTask::Init(SlRenderContext& context, const TexturePtr& first, const TexturePtr& second, const TexturePtr& third, const TexturePtr& fourth,
	const TexturePtr& depth)
{
	m_buffer0 = first;
	m_buffer1 = second;
	m_buffer2 = third;
	m_buffer3 = fourth;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_renderState.m_bits.m_colourWriteMask = 0xF;
	m_renderState.m_bits2.m_colourWriteMask = 0;
	m_renderState.m_bits.m_colourWriteMask1 = 0xF;
	m_renderState.m_bits2.m_colourWriteMask1 = 0;
	m_renderState.m_bits.m_colourWriteMask2 = 0xF;
	m_renderState.m_bits2.m_colourWriteMask2 = 0;
	m_renderState.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_masks[1] |= SlRenderStateMask1_ColourWriteMask | SlRenderStateMask1_ColourWriteMask1 | SlRenderStateMask1_ColourWriteMask2;
	m_modelMask = SlScenePass_Opaque | SlScenePass_AlphaTest;
	m_renderTarget.m_colour[0].m_texture = m_buffer0;
	m_renderTarget.m_colour[1].m_texture = m_buffer1;
	m_renderTarget.m_colour[2].m_texture = m_buffer2;
	m_renderTarget.m_colour[3].m_texture = m_buffer3;
	m_renderTarget.m_depth = depth;
	m_renderTarget.m_depthFlags = kDepthFlag_Write;
	m_gatherFlags = 2;
	m_clear.m_flags = kClear_Depth | kClear_Stencil;
	m_renderMode = m_buffer3.Get() == 0 ? 9 : 11;
	const unsigned int width = m_buffer0->m_width;
	const unsigned int height = m_buffer0->m_height;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_quad = CreateScreenQuad(context);
	m_clearMaterial = SlMaterial2_Allocate();
	m_binding = SlMaterialBinding_Create();
	SlMaterial2* const material = m_clearMaterial.Get();
	// (each name is hashed as a literal of its own length, so there are two lookups)
	if (m_buffer3.Get() == 0)
	{
		material->Instance(context, SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("gbufferclear.material")>::Calc("gbufferclear.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1));
	}
	else
	{
		material->Instance(context, SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("gbufferdepthclear.material")>::Calc("gbufferdepthclear.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1));
	}
	{
		const SlResPtr<SlShader> shader = material->GetShader(context);
		m_binding->Create(context, shader, m_quad->m_declaration);
	}
	material->m_binding = m_binding;
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneSortList), 16);
	SlSceneSortList* const list = new (memory) SlSceneSortList();
	m_pSortList = list;
	list->Init(4096);
}

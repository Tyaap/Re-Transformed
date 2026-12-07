#include "Libraries/Water/Common/WaterNodes.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Water13Renderable.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Water13Quad.h"
#include <d3d9.h>
#include <emmintrin.h>
#include <new>
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "Libraries/Water/Common/WaterTrail.h"

void WaterRenderable_DrawColour(SlRenderContext& context, Water13Renderable* renderable)
{
	if (renderable->m_shader.Get() == 0)
	{
		return;
	}
	const bool wireframe = (renderable->m_debugFlags & 1) != 0;
	if (wireframe)
	{
		SlRenderState state;
		WaterRenderState_SetWireframe(state);
		SlRenderStateManager::PushState(context, state, 1);
	}
	renderable->m_shader->SetColourShader(context);
	WaterScene_DrawSimulationBatch(context, &renderable->m_batch);
	renderable->m_shader->UnSetColourShader(context);
	if (wireframe)
	{
		WaterRenderState_Pop(context);
	}
}

void WaterRenderable_DrawDepth(SlRenderContext& context, Water13Renderable* renderable)
{
	if (renderable->m_shader.Get() == 0)
	{
		return;
	}
	const bool wireframe = (renderable->m_debugFlags & 1) != 0;
	if (wireframe)
	{
		SlRenderState state;
		WaterRenderState_SetWireframe(state);
		SlRenderStateManager::PushState(context, state, 1);
	}
	renderable->m_shader->SetDepthShader(context);
	WaterScene_DrawSimulationBatch(context, &renderable->m_batch);
	renderable->m_shader->UnSetDepthShader(context);
	if (wireframe)
	{
		WaterRenderState_Pop(context);
	}
}

// a point between two others, every member blended by t
void WaterTrailPoint_Lerp(Water13GridCell* out, const Water13GridCell* from, const Water13GridCell* to, const SlSimdMath::SlVector4* t)
{
	SlSimdMath::SlVec(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(SlSimdMath::SlVec(*t).m, SlSimdMath::SlVec(*t).m, 0), _mm_sub_ps(SlSimdMath::SlVec(to->m_centre).m, SlSimdMath::SlVec(from->m_centre).m)), SlSimdMath::SlVec(from->m_centre).m)).Store(out->m_centre);
	SlSimdMath::SlVec(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(SlSimdMath::SlVec(*t).m, SlSimdMath::SlVec(*t).m, 0), _mm_sub_ps(SlSimdMath::SlVec(to->m_normal).m, SlSimdMath::SlVec(from->m_normal).m)), SlSimdMath::SlVec(from->m_normal).m)).Store(out->m_normal);
	SlSimdMath::SlVec(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(SlSimdMath::SlVec(*t).m, SlSimdMath::SlVec(*t).m, 0), _mm_sub_ps(SlSimdMath::SlVec(to->m_axis).m, SlSimdMath::SlVec(from->m_axis).m)), SlSimdMath::SlVec(from->m_axis).m)).Store(out->m_axis);
	SlSimdMath::SlVec(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(SlSimdMath::SlVec(*t).m, SlSimdMath::SlVec(*t).m, 0), _mm_sub_ps(SlSimdMath::SlVec(to->m_position).m, SlSimdMath::SlVec(from->m_position).m)), SlSimdMath::SlVec(from->m_position).m)).Store(out->m_position);
	SlSimdMath::SlVec(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(SlSimdMath::SlVec(*t).m, SlSimdMath::SlVec(*t).m, 0), _mm_sub_ps(SlSimdMath::SlVec(to->m_lighting).m, SlSimdMath::SlVec(from->m_lighting).m)), SlSimdMath::SlVec(from->m_lighting).m)).Store(out->m_lighting);
}

int WaterRenderNode::Id() const
{
	return WaterRenderNode::ClassId();
}

int WaterRenderNode::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(WaterRenderNode::ClassId()) || SlSceneEntity::Is(id) != 0;
}

// the result in EDI
SlSceneRef<WaterRenderNode> WaterRenderNode_Create()
{
	return SlSceneRef<WaterRenderNode>(new (g_SlSceneAllocator.m_pAllocLow(0xE0, 0x10)) WaterRenderNode());
}

// (the object in ESI)
WaterRenderNode::WaterRenderNode()
{
	m_pTrail = 0;
}

void WaterRenderNode::GatherRenderables(SlRenderContext&, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & flags) != 0)
	{
		SlSceneSortEntry* const entry = list->Add();
		const float key = static_cast<float>(pass != 0 ? 1000000.0 - 10.0 : 1000000.0 + 10.0);
		entry->m_depthKey = key;
		entry->m_key[1] = 0x42;
		entry->m_pEntity = this;
		entry->m_data = 1;
	}
}

void WaterRenderNode::Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int)
{
	SlModelLibrary::SetWorldMatrix(context, m_matrix);
	WaterTrail_Render(context, m_pTrail, pass);
}

int WaterSimulationNode::Id() const
{
	return WaterSimulationNode::ClassId();
}

int WaterSimulationNode::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(WaterSimulationNode::ClassId()) || SlSceneEntity::Is(id) != 0;
}

// (the object in ESI)
WaterSimulationNode::WaterSimulationNode()
{
	m_passFlags = 4;
}

WaterSimulationNode::~WaterSimulationNode()
{
	m_renderable = SlResPtr<Water13Renderable>();
}

void WaterSimulationNode::GatherRenderables(SlRenderContext&, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & flags) != 0)
	{
		const float depth = static_cast<float>(m_renderable->m_sortDepth);
		if (depth < 1e20)
		{
			SlSceneSortEntry* const entry = list->Add();
			entry->m_depthKey = static_cast<float>(pass != 0 ? 1000000.0 - depth : depth + 1000000.0);
			entry->m_key[1] = 0x40;
			entry->m_pEntity = this;
			entry->m_data = 1;
		}
		if ((flags & 4) != 0)
		{
			SlSceneSortEntry* const entry = list->Add();
			entry->m_depthKey = static_cast<float>(pass != 0 ? 1000000.0 - depth : depth + 1000000.0);
			entry->m_key[1] = 0x44;
			entry->m_pEntity = this;
			entry->m_data = 0;
		}
	}
}

void WaterSimulationNode::Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int)
{
	if (m_renderable.Get() != 0)
	{
		SlModelLibrary::SetWorldMatrix(context, m_matrix);
		if (pass != 0)
		{
			WaterRenderable_DrawColour(context, m_renderable.Get());
		}
		else
		{
			WaterRenderable_DrawDepth(context, m_renderable.Get());
		}
	}
}

SlResPtr<Water13Renderable> WaterSimulationNode::GetRenderable() const
{
	return m_renderable;
}

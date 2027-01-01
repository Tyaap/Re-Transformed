#include "WaterNodes.h"
#include "WaterReflections.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Water13Renderable.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlMaths/Common/SlSimd.h"
#include "Water13Quad.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "WaterTrail.h"
#include <d3d9.h>
#include <new>

void WaterRenderable_DrawColour(SlRenderContext& context, Water13Renderable* renderable)
{
	if (renderable->m_shader.Get() == 0)
	{
		return;
	}
	const bool wireframe = (renderable->m_debugFlags & Water13Renderable::kDebug_Wireframe) != 0;
	if (wireframe)
	{
		SlRenderState state;
		WaterRenderState_SetWireframe(state);
		SlRenderStateManager::PushState(context, state, 1);
	}
	renderable->m_shader->SetColourShader(context);
	WaterReflections::DrawShadows(context, &renderable->m_batch);  // not in the original
	Water13Renderable_Platform_Render(context, &renderable->m_batch);
	WaterReflections::Draw(context, &renderable->m_batch);  // not in the original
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
	const bool wireframe = (renderable->m_debugFlags & Water13Renderable::kDebug_Wireframe) != 0;
	if (wireframe)
	{
		SlRenderState state;
		WaterRenderState_SetWireframe(state);
		SlRenderStateManager::PushState(context, state, 1);
	}
	renderable->m_shader->SetDepthShader(context);
	Water13Renderable_Platform_Render(context, &renderable->m_batch);
	renderable->m_shader->UnSetDepthShader(context);
	if (wireframe)
	{
		WaterRenderState_Pop(context);
	}
}

// a point between two others, every member blended by t
void WaterTrailPoint_Lerp(Water13GridCell* out, const Water13GridCell* from, const Water13GridCell* to, const SlSimdMath::SlVector4* t)
{
	using namespace SlSimdMath;
	(SplatX(SlVec(*t)) * (SlVec(to->m_centre) - SlVec(from->m_centre)) + SlVec(from->m_centre)).Store(out->m_centre);
	(SplatX(SlVec(*t)) * (SlVec(to->m_normal) - SlVec(from->m_normal)) + SlVec(from->m_normal)).Store(out->m_normal);
	(SplatX(SlVec(*t)) * (SlVec(to->m_axis) - SlVec(from->m_axis)) + SlVec(from->m_axis)).Store(out->m_axis);
	(SplatX(SlVec(*t)) * (SlVec(to->m_position) - SlVec(from->m_position)) + SlVec(from->m_position)).Store(out->m_position);
	(SplatX(SlVec(*t)) * (SlVec(to->m_lighting) - SlVec(from->m_lighting)) + SlVec(from->m_lighting)).Store(out->m_lighting);
}

int WaterTrailSceneObject::Id() const
{
	return WaterTrailSceneObject::ClassId();
}

int WaterTrailSceneObject::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(WaterTrailSceneObject::ClassId()) || SlSceneEntity::Is(id) != 0;
}

SlSceneRef<WaterTrailSceneObject> WaterTrailSceneObject_Create()
{
	return SlSceneRef<WaterTrailSceneObject>(new (g_SlSceneAllocator.m_pAllocLow(sizeof(WaterTrailSceneObject), 16)) WaterTrailSceneObject());
}

WaterTrailSceneObject::WaterTrailSceneObject()
{
	m_pTrail = 0;
}

void WaterTrailSceneObject::GatherRenderables(SlRenderContext&, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & flags) != 0)
	{
		SlSceneSortEntry* const entry = list->Add();
		const float key = static_cast<float>(pass != 0 ? 1000000.0 - 10.0 : 1000000.0 + 10.0);
		entry->m_depthKey = key;
		entry->m_key[1] = 66;
		entry->m_pEntity = this;
		entry->m_data = 1;
	}
}

void WaterTrailSceneObject::Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int)
{
	SlModelLibrary::SetWorldMatrix(context, m_matrix);
	WaterTrail_Render(context, m_pTrail, pass);
}

int Water13SceneObject::Id() const
{
	return Water13SceneObject::ClassId();
}

int Water13SceneObject::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(Water13SceneObject::ClassId()) || SlSceneEntity::Is(id) != 0;
}

Water13SceneObject::Water13SceneObject()
{
	m_passFlags = SlScenePass_Translucent;
}

Water13SceneObject::~Water13SceneObject()
{
	m_renderable = SlResPtr<Water13Renderable>();
}

void Water13SceneObject::GatherRenderables(SlRenderContext&, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & flags) != 0)
	{
		const float depth = static_cast<float>(m_renderable->m_sortDepth);
		if (depth < 1e20)
		{
			SlSceneSortEntry* const entry = list->Add();
			entry->m_depthKey = static_cast<float>(pass != 0 ? 1000000.0 - depth : depth + 1000000.0);
			entry->m_key[1] = 64;
			entry->m_pEntity = this;
			entry->m_data = 1;
		}
		if ((flags & SlScenePass_Translucent) != 0)
		{
			SlSceneSortEntry* const entry = list->Add();
			entry->m_depthKey = static_cast<float>(pass != 0 ? 1000000.0 - depth : depth + 1000000.0);
			entry->m_key[1] = 68;
			entry->m_pEntity = this;
			entry->m_data = 0;
		}
	}
}

void Water13SceneObject::Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int)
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

SlResPtr<Water13Renderable> Water13SceneObject::GetRenderable() const
{
	return m_renderable;
}

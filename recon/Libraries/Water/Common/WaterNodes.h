#pragma once
// The two scene entities that draw water: one for a renderable and one for a simulation, allocated
// from the scene library. Guessed: the class names.
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/PcDx9/SlRenderStateManager_Platform.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ShaderDefinitionBase.h"
#include "Water13Simulation.h"
#include "Water13Renderable.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneRef.h"

namespace SlSimdMath { class SlVector4; }

struct Water13GridCell;

class SlSceneSortList;

class WaterTrail;

class WaterTrailSceneObject : public SlSceneEntity
{
public:
	WaterTrailSceneObject();  // 0x00461F90
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const; // 0x00461E70
	virtual int Is(unsigned int id); // 0x00461EA0
	virtual void Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int);  // 0x00462020
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x00461FB0

	WaterTrail* m_pTrail; // +0xD0
	char m_unknownD4[0xC];
};

class Water13SceneObject : public SlSceneEntity
{
public:
	Water13SceneObject();  // 0x00468EA0
	virtual ~Water13SceneObject();  // 0x00468F10
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const; // 0x00468E00
	virtual int Is(unsigned int id); // 0x00468E30
	virtual void Process(SlRenderContext& context, unsigned int, unsigned int pass, unsigned int);  // 0x004690F0
	virtual void GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list);  // 0x00468FF0

	SlResPtr<Water13Renderable> GetRenderable() const;  // 0x00469150
	// the entity's local sphere follows the renderable's bounds
	void SetRenderable(const SlResPtr<Water13Renderable>& renderable)
	{
		m_renderable = renderable;
		if (m_renderable.Get() != 0)
		{
			const __m128 axis = SlSimdMath::LoadFloats(&m_renderable->m_bounds[4]);
			const __m128 squares = _mm_mul_ps(axis, axis);
			const __m128 total = _mm_add_ss(_mm_shuffle_ps(squares, squares, 0xAA), _mm_add_ss(_mm_shuffle_ps(squares, squares, 0x55), squares));
			const __m128 root = _mm_sqrt_ss(total);
			const __m128 radius = _mm_shuffle_ps(root, root, 0);
			const __m128 centre = SlSimdMath::LoadFloats(&m_renderable->m_bounds[0]);
			SlSimdMath::SlVec(_mm_shuffle_ps(centre, _mm_unpackhi_ps(centre, radius), 0xC4)).Store(m_boundingSphere);
			UpdateCullSphere();
		}
	}

	SlResPtr<Water13Renderable> m_renderable; // +0xD0
	char m_unknownD4[0xC];
};

// what a render command tells the render thread about a simulation entity: where it now is, and the entity itself.
struct WaterEntityPlacement
{
	SlSimdMath::SlMatrix4 m_matrix; // +0x00
	Water13SceneObject* m_pEntity; // +0x40
	char m_unknown44[0xC];
};

struct WaterEntityCommand
{
	void* m_pCall; // +0x00 none
	void (*m_pFunction)(SlRenderContext&, void*); // +0x04
	WaterEntityPlacement* m_pPayload; // +0x08
	unsigned int m_size; // +0x0C
	WaterEntityPlacement m_payload; // +0x10
};

// pops the render state stack and applies the state it returns to
inline void WaterRenderState_Pop(SlRenderContext& context)
{
	if (context.m_stateDepth != 0)
	{
		--context.m_stateDepth;
	}
	SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 0);
}

// the state a water body draws with when its debug flag is set: wireframe fill mode
inline void WaterRenderState_SetWireframe(SlRenderState& state)
{
	state.m_masks[0] = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	state.m_bits.m_fillMode = SlFillMode_Wireframe;
	state.m_masks[1] = SlRenderStateMask1_FillMode;
	state.m_values2[1] |= SlRenderStateMask1_FillMode;
}

void WaterTrailPoint_Lerp(Water13GridCell* out, const Water13GridCell* from, const Water13GridCell* to, const SlSimdMath::SlVector4* t);  // 0x00461DE0
SlSceneRef<WaterTrailSceneObject> WaterTrailSceneObject_Create();  // 0x00461F10

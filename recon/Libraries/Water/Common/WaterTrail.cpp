#include "WaterTrail.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Water13SplashTypes.h"
#include "WaterManager.h"
#include "WaterTrailTypes.h"
#include "WaterTrailDefinition.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "WaterNodes.h"
#include "ClassWaterCallback.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Water13Renderable.h"
#include "Water13Simulation.h"
#include "Water13SimulationProperties.h"
#include "WaterSceneTaskGuard.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "WaterSceneTaskHD.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "SePostFx/Common/SlLensFlareState.h"
#include "SeCore/Common/SeTickRate.h"
#include <d3d9.h>
#include <string.h>
#include <stdlib.h>
#include <emmintrin.h>
#include <malloc.h>
#include <math.h>
#include <new>

void WaterTrailPool_PushFree(WaterTrailSegment* segment);  // 0x004625E0
WaterTrailSegment* WaterTrailPool_PopFree(Water13Simulation* simulation); // 0x004625B0

namespace
{
	const unsigned int kWaterTrailPoolSegments = 64;
	const unsigned int kWaterTask_External = 0x80000000;
}

SlSimdMath::SlVector4 g_Water_RenderTime;  // 0x00EC00A0
SlResPtr<SlVertexDeclaration> g_WaterTrail_VertexDeclaration;  // 0x00EC009C
SlSimdMath::SlVec g_WaterTrail_NewRowDistances(9.0f, 9.0f, -0.996f, 0.0f); // 0x00EC00B0 the distances that end a cross-section
SlSimdMath::SlVec g_WaterTrail_SegmentLife(3.0f, 3.0f, 3.0f, 3.0f);  // 0x00EC00C0 a segment's life
SlSimdMath::SlVec g_WaterTrail_SpreadRate(1.0f, 1.0f, 1.0f, 1.0f);  // 0x00EC00D0 how fast the ribbon spreads
SlSimdMath::SlVec g_WaterTrail_SpreadStart(0.2f, 0.2f, 0.2f, 0.2f);  // 0x00EC00E0 and from where

WaterTrailSegment* g_WaterTrailPool;  // 0x00E9A938
WaterTrailSegment* g_WaterTrailPool_FreeList;  // 0x00E9A93C

// the vertex layout, the pool of segments (all on the free list) and the streams
void WaterTrail::OnCreateStaticData(SlRenderContext& context, void*)
{
	g_WaterTrail_VertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = g_WaterTrail_VertexDeclaration->SetNumElements(context, 4);
	elements[0].Set(0, 0, SlVertexElementType_Float, 4, SlVertexElementUsage_Position);
	elements[1].Set(0, 16, SlVertexElementType_Float, 4, SlVertexElementUsage_Normal);
	elements[2].Set(0, 32, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 48, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord, 1);
	g_WaterTrail_VertexDeclaration->Create(context);

	WaterTrailSegment* const pool = new (16) WaterTrailSegment[kWaterTrailPoolSegments];
	g_WaterTrailPool = pool;
	pool[0].m_pNext = 0;
	WaterTrailSegment* segment = pool;
	for (unsigned int left = kWaterTrailPoolSegments - 1; left != 0; --left)
	{
		g_WaterTrailPool_FreeList = segment + 1;
		segment[1].m_pNext = segment;
		segment = g_WaterTrailPool_FreeList;
	}
	WaterScene_CreateTrailStreams(context);
	g_Water_RenderTime = SlSimdMath::SlVec::Zero();
}

void WaterTrail::OnDestroyStaticData(SlRenderContext&, void*)
{
	WaterScene_DestroyTrailStreams();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(g_WaterTrailPool, 1);
	g_WaterTrailPool = 0;
	g_WaterTrailPool_FreeList = 0;
	g_WaterTrail_VertexDeclaration = SlResPtr<SlVertexDeclaration>();
}

// joins the manager's list and takes the trail definition with this tag, else an untagged one
WaterTrail::WaterTrail(const char* tag)
	: m_active(0), m_startAlpha(0.0f), m_alphaSlope(0.0f), m_lastAlpha(0.0f), m_pFirstSegment(0),
	m_pCurrentSegment(0), m_pNext(0), m_platform(*this), m_emitting(false), m_emitsSinceRow(0)
{
	WaterManager* const manager = WaterManager::ms_pSE_RTTI_SINGLETON;
	manager->AddTrail(this);

	m_node = WaterRenderNode_Create();
	WaterRenderNode* const node = m_node.Get();
	node->SetLayerMask(0x4000003F);
	m_node.Get()->m_passFlags = 4;
	m_node.Get()->m_pTrail = this;
	SlRenderer::AddRenderTask(this, &WaterTrail::OnCreateTrail, 0, 0);

	manager->m_definitionLock.Lock();
	++manager->m_definitionWalks;
	for (SeManagedNodeMap::const_iterator entry = manager->m_pDefinitions->begin(), end = manager->m_pDefinitions->end(); entry != end; ++entry)
	{
		if (entry->second->DerivesFrom(WaterTrailDefinitionNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		if (tag != 0 && _stricmp(entry->second->GetTag(), tag) == 0)
		{
			m_pDefinition = static_cast<WaterTrailDefinitionNode*>(entry->second);
			break;
		}
		if (m_pDefinition.Get() == 0 && (_stricmp(entry->second->GetTag(), "NoTag") == 0 || (entry->second->m_pTag != 0 && entry->second->m_pTag[0] == 0)))
		{
			m_pDefinition = static_cast<WaterTrailDefinitionNode*>(entry->second);
		}
	}
	--manager->m_definitionWalks;
	manager->m_definitionLock.Unlock();
}

// the render thread's half of creating a trail
void WaterTrail::OnCreateTrail(SlRenderContext& context, void*)
{
	if (m_pDefinition.Get() != 0)
	{
		WaterTrailDefinition_InstanceMaterial(m_pMaterial, 0, m_pDefinition.Get(), context);
	}
	if (m_pMaterial.Get() != 0)
	{
		WaterSceneTaskHD_AddUnique(&g_WaterSceneTask_DrawList, m_node.Get());
		SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_node.Get()));
	}
}

// the render thread's half of Destroy: out of the scene, then a water task frees the trail
void WaterTrail::OnDestroyTrail(SlRenderContext&, void*)
{
	if (m_pMaterial.Get() != 0)
	{
		SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_node.Get()));
		WaterSceneTaskHD_RemoveValue(&g_WaterSceneTask_DrawList, m_node.Get());
	}
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(WaterManager::ms_pSE_RTTI_SINGLETON->AllocTask(32));
	new (header + 1) ClassWaterCallback< WaterTrail>(this, &WaterTrail::DeleteTask);
	header->m_dataOffset = 0;
	header->m_size = kWaterTask_External | 0x20;
}

void WaterTrail::DeleteTask(void*)
{
	m_node = SlSceneRef<WaterRenderNode>();
	m_pMaterial = SlResPtr<SlMaterial2>();
	m_pDefinition = static_cast<WaterTrailDefinitionNode*>(0);
	while (m_pFirstSegment != 0)
	{
		WaterTrailSegment* const segment = m_pFirstSegment;
		m_pFirstSegment = segment->m_pNext;
		WaterTrailPool_PushFree(segment);
	}
	this->~WaterTrail();
	g_SlRenderAllocator.Free(this);
}

void WaterTrail::Destroy()
{
	WaterRenderNode* const node = m_node.Get();
	node->SetLayerMask(0);
	WaterManager::ms_pSE_RTTI_SINGLETON->RemoveTrail(this);
	SlRenderer::AddRenderTask(this, &WaterTrail::OnDestroyTrail, 0, 0);
}

// a water task (queued when the boat's trail is switched off): the next update starts a new segment
void WaterTrail::EndSegment(void*)
{
	m_pCurrentSegment = 0;
}

WaterTrail::~WaterTrail()
{
}

WaterTrailSegment::WaterTrailSegment()
{
	m_boundsMin = SlSimdMath::SlVec(10000000.0f, 10000000.0f, 10000000.0f, 10000000.0f);
	m_boundsMax = SlSimdMath::SlVec(-10000000.0f, -10000000.0f, -10000000.0f, -10000000.0f);
	Reset(0);
}

// the segment emptied and laid on a simulation
void WaterTrailSegment::Reset(const Water13Simulation* simulation)
{
	SlSimdMath::SlVec::Splat(10000000.0f).Store(m_boundsMin);
	SlSimdMath::SlVec::Splat(-10000000.0f).Store(m_boundsMax);
	m_job.m_count = 0;
	m_pSimulation = simulation;
	m_pNext = 0;
}

// a cross-section added at the segment's current count: the ribbon's length runs on from the previous centre
void WaterTrailSegment_AddRow(WaterTrailSegment* segment, const Water13GridCell* right, const Water13GridCell* left, const Water13GridCell* centre)
{
	using namespace SlSimdMath;
	const unsigned int row = segment->m_job.m_count - 3;
	segment->m_positions[row] = left->m_centre;
	SetW(SlVec(left->m_normal), SlVec(g_SlVector4_One)).Store(segment->m_velocities[row]);
	segment->m_colours[row] = left->m_position;
	segment->m_extras[row] = left->m_lighting;
	segment->m_positions[row + 1] = centre->m_centre;
	ClearW(SlVec(centre->m_normal)).Store(segment->m_velocities[row + 1]);
	segment->m_colours[row + 1] = centre->m_position;
	segment->m_extras[row + 1] = centre->m_lighting;
	segment->m_positions[row + 2] = right->m_centre;
	SetW(SlVec(right->m_normal), SlVec(g_SlVector4_One)).Store(segment->m_velocities[row + 2]);
	segment->m_colours[row + 2] = right->m_position;
	segment->m_extras[row + 2] = right->m_lighting;
	if (segment->m_job.m_count == 3)
	{
		Min(SlVec(left->m_centre), SlVec(right->m_centre)).Store(segment->m_boundsMin);
		Max(SlVec(left->m_centre), SlVec(right->m_centre)).Store(segment->m_boundsMax);
		ClearW(SlVec(left->m_axis)).Store(segment->m_lengths[row]);
		ClearW(SlVec(centre->m_axis)).Store(segment->m_lengths[row + 1]);
		ClearW(SlVec(right->m_axis)).Store(segment->m_lengths[row + 2]);
		return;
	}
	const SlVec delta = SlVec(centre->m_centre) - segment->m_positions[segment->m_job.m_count - 5];
	const SlVec length = SplatX(Sqrt(LengthSq3(delta))) + segment->m_lengths[row - 2];
	SetW(SlVec(left->m_axis), length).Store(segment->m_lengths[row]);
	SetW(SlVec(centre->m_axis), length).Store(segment->m_lengths[row + 1]);
	SetW(SlVec(right->m_axis), length).Store(segment->m_lengths[row + 2]);
	Min(SlVec(segment->m_boundsMin), SlVec(left->m_centre)).Store(segment->m_boundsMin);
	Max(SlVec(segment->m_boundsMax), SlVec(left->m_centre)).Store(segment->m_boundsMax);
	Min(SlVec(segment->m_boundsMin), SlVec(right->m_centre)).Store(segment->m_boundsMin);
	Max(SlVec(segment->m_boundsMax), SlVec(right->m_centre)).Store(segment->m_boundsMax);
}

// a new segment starts with the previous one's last cross-section, so that the ribbon is unbroken
void WaterTrailSegment::Attach(WaterTrailSegment* previous)
{
	const unsigned int last = previous->m_job.m_count - 3;
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_positions[i] = previous->m_positions[last + i];
		m_velocities[i] = previous->m_velocities[last + i];
		m_lengths[i] = previous->m_lengths[last + i];
		m_colours[i] = previous->m_colours[last + i];
		m_extras[i] = previous->m_extras[last + i];
	}
	m_job.m_count = 3;
	SlSimdMath::Min(SlSimdMath::SlVec(m_positions[0]), SlSimdMath::SlVec(m_positions[2])).Store(m_boundsMin);
	SlSimdMath::Max(SlSimdMath::SlVec(m_positions[0]), SlSimdMath::SlVec(m_positions[2])).Store(m_boundsMax);
}

// the trail's material constants (the light scaled, the water time) and its ribbon
// Not from the original game: how far (seconds) the display frame is past the water time the trails
// were last given. The trails are drawn at the frame's time: the ages that fade and spread them use it, and the
// newest cross-section, still being laid by the boat, is carried on to where the boat is drawn (WaterTrail_Fill).
// The water manager runs at every tick, so the time given is the newest tick's and the frame is behind it
// (at rate 60, the 60 Hz tick's: the same). Read on the render thread and on the water thread, which builds the frame's ribbons while the
// render thread waits for it.
static float WaterTrail_FrameOffset()
{
	return -SeTickRate::g_renderStepBehind;
}

void WaterTrail_Render(SlRenderContext& context, WaterTrail* trail, unsigned int pass)
{
	if (trail->m_pFirstSegment == 0 || trail->m_pMaterial.Get() == 0)
	{
		return;
	}
	SlConstantBuffer* const buffer = trail->m_pMaterial.Get()->m_pConstantBuffers[0];
	float* constants = 0;
	if (buffer != 0)
	{
		buffer->m_locked = 1;
		constants = buffer->m_platform.m_pBuffer->m_pData;
	}
	const float scale = trail->m_pDefinition->m_lightScale;
	__declspec(align(16)) float light[4];
	_mm_store_ps(light, _mm_mul_ps(_mm_set1_ps(scale), g_Water13_LightVector));
	constants[0] = light[0];
	constants[1] = light[1];
	constants[2] = light[2];
	constants[3] = light[3];
	const float frameOffset = WaterTrail_FrameOffset();
	constants[4] = g_Water_RenderTime[0] + frameOffset;
	constants[5] = g_Water_RenderTime[1] + frameOffset;
	constants[6] = g_Water_RenderTime[2] + frameOffset;
	constants[7] = g_Water_RenderTime[3] + frameOffset;
	trail->m_pMaterial.Get()->UnlockConstants(0);
	SlMaterial2_Platform::Set(context, &trail->m_pMaterial.Get()->m_platform, pass, 0, false);
	const bool wireframe = (trail->m_pDefinition->m_debugFlags & 1) != 0;
	if (wireframe)
	{
		SlRenderState state;
		WaterRenderState_SetWireframe(state);
		SlRenderStateManager::PushState(context, state, 1);
	}
	trail->m_platform.Render(context);
	if (wireframe)
	{
		WaterRenderState_Pop(context);
	}
	trail->m_pMaterial.Get()->Unset(context);
}

// a surface record copied
void WaterQuad_Copy(Water13GridCell* destination, const Water13GridCell* source)
{
	destination->m_centre = source->m_centre;
	destination->m_normal = source->m_normal;
	destination->m_axis = source->m_axis;
	destination->m_position = source->m_position;
	destination->m_lighting = source->m_lighting;
}

// a boat's update on the render thread: the cross-section under way moves with the hull, and a new
// one is left behind once it has strayed far enough from the last one
void WaterTrail::OnEmit(void* taskData)
{
	using namespace SlSimdMath;
	const WaterTrailEmitData* const data = static_cast<const WaterTrailEmitData*>(taskData);
	const unsigned int active = data->m_active;
	++SeTickRate::g_statTrailEmits;  // not in the original: self test
	if (active == 0 && m_active == 0)
	{
		m_pCurrentSegment = 0;
		m_lastAlpha = 0.0f;
		return;
	}
	float alpha = static_cast<float>((data->m_speed - 7.0) / 13.0);
	if (alpha < 0.0f)
	{
		alpha = 0.0f;
	}
	else if (alpha > 1.0f)
	{
		alpha = 1.0f;
	}
	alpha = static_cast<float>(0.5 - fabs(static_cast<float>(data->m_foam - 0.5))) * alpha;
	if (m_active != active)
	{
		alpha = 0.0f;
	}
	m_active = active;
	const SlVec alphas = SlVec::Splat(alpha);

	const float nearAmount = data->m_sideSpeed * 2.0 > 0.0f ? static_cast<float>(data->m_sideSpeed * 2.0) : 0.0f;
	const float farAmount = data->m_sideSpeed * -2.0 > 0.0f ? static_cast<float>(data->m_sideSpeed * -2.0) : 0.0f;
	const float speedScale = static_cast<float>(data->m_speed * static_cast<double>(0.2f));
	float rightAmount = static_cast<float>((2.0 - nearAmount) * speedScale + 1.0);
	if (rightAmount < 1.0f)
	{
		rightAmount = 1.0f;
	}
	else if (rightAmount > 3.0f)
	{
		rightAmount = 3.0f;
	}
	float leftAmount = static_cast<float>((2.0 - farAmount) * speedScale + 1.0);
	if (leftAmount < 1.0f)
	{
		leftAmount = 1.0f;
	}
	else if (leftAmount > 3.0f)
	{
		leftAmount = 3.0f;
	}

	Water13GridCell nearPoint;
	Water13GridCell farPoint;
	Water13GridCell centre;
	Water13GridCell left;
	Water13GridCell right;
	SlVector4 blend;
	SlVec(_mm_set_ss(nearAmount)).Store(blend);
	WaterTrailPoint_Lerp(&nearPoint, &data->m_nearLeft, &data->m_farLeft, &blend);
	SlVec(_mm_set_ss(farAmount)).Store(blend);
	WaterTrailPoint_Lerp(&farPoint, &data->m_nearRight, &data->m_farRight, &blend);
	SlVec(_mm_set_ss(0.5f)).Store(blend);
	WaterTrailPoint_Lerp(&centre, &nearPoint, &farPoint, &blend);
	SlVec(_mm_set_ss(leftAmount)).Store(blend);
	WaterTrailPoint_Lerp(&left, &farPoint, &nearPoint, &blend);
	SlVec(_mm_set_ss(rightAmount)).Store(blend);
	WaterTrailPoint_Lerp(&right, &nearPoint, &farPoint, &blend);

	// Not in the original: an emit at a tick is stamped with the water's time at that tick: the time handed on
	// before it (g_Water_RenderTime moves on at each update of the water manager, every tick above 60 Hz:
	// WaterManager::OnUpdate) and the steps since (none once handed on: the original's stamp)
	const SlVec time = SlVec(g_Water_RenderTime) + SlVec::Splat(data->m_timeAhead);
	SetW(SlVec(right.m_centre), time).Store(right.m_centre);
	SetW(SlVec(left.m_centre), time).Store(left.m_centre);
	SetW(SlVec(centre.m_centre), time).Store(centre.m_centre);
	SetW(SlVec(centre.m_lighting), alphas).Store(centre.m_lighting);
	SetW(SlVec(left.m_lighting), alphas).Store(left.m_lighting);
	SetW(SlVec(right.m_lighting), alphas).Store(right.m_lighting);

	bool newRow = true;
	if (m_pCurrentSegment != 0)
	{
		if (m_pCurrentSegment->m_pSimulation == data->m_pSimulation)
		{
			const SlVec across = SlVec(left.m_centre) - SlVec(right.m_centre);
			const SlVec rightMoved = SlVec(right.m_centre) - m_lastLeft;
			const SlVec leftMoved = SlVec(left.m_centre) - m_lastRight;
			const float dot = Dot3(Normalise3(across), SlVec(m_lastAcross)).X();
			const SlVec moved = Make4(SlVec::Scalar(Dot3(rightMoved, rightMoved).X()), SlVec::Scalar(Dot3(leftMoved, leftMoved).X()),
				SlVec::Scalar(dot), SlVec::Scalar(0.0f));
			newRow = false;
			if ((MoveMask(CmpLt(g_WaterTrail_NewRowDistances, moved)) & 7) != 0)
			{
				newRow = true;
			}
			// Not in the original: above 60 Hz the emits come a tick apart, the head moving a fraction of a
			// 60 Hz tick's way, so the fade's slope (its change over the way since the last cross-section) is tested
			// once a 60 Hz tick's emits have passed, as the original's one emit a tick: the cross-sections it starts
			// keep their spacing (distance and turn above are lengths, the same at any rate)
			++m_emitsSinceRow;
			const unsigned int perTick = data->m_emitsPerTick > 1 ? data->m_emitsPerTick : 1;
			const float slope = (alpha - m_startAlpha) / Sqrt(SlVec::Scalar(LengthSq3(SlVec(centre.m_centre) - m_lastCentre).X())).X();
			if (m_emitsSinceRow >= perTick)
			{
				if (fabs(static_cast<float>(slope - m_alphaSlope)) > static_cast<double>(0.025f))
				{
					newRow = true;
				}
				else
				{
					m_alphaSlope = slope;
				}
			}
		}
		else
		{
			m_pCurrentSegment = 0;
		}
	}

	if (m_pCurrentSegment == 0 || (newRow && m_pCurrentSegment->m_job.m_count >= kWaterTrailSegmentRows))
	{
		WaterTrailSegment* const segment = WaterTrailPool_PopFree(data->m_pSimulation);
		if (segment == 0)
		{
			return;
		}
		segment->m_pNext = m_pFirstSegment;
		m_pFirstSegment = segment;
		if (m_pCurrentSegment != 0)
		{
			segment->Attach(m_pCurrentSegment);
		}
		else
		{
			segment->m_job.m_count += 3;
			WaterTrailSegment_AddRow(segment, &left, &right, &centre);
		}
		m_pCurrentSegment = segment;
	}
	if (newRow && m_pCurrentSegment != 0)
	{
		WaterTrailSegment* const segment = m_pCurrentSegment;
		m_lastLeft = segment->m_positions[segment->m_job.m_count - 3];
		m_lastCentre = segment->m_positions[segment->m_job.m_count - 2];
		const SlVec last(segment->m_positions[segment->m_job.m_count - 1]);
		(SlVec(m_lastLeft) - last).Store(m_lastAcross);
		last.Store(m_lastRight);
		Normalise3(SlVec(m_lastAcross)).Store(m_lastAcross);
		m_pCurrentSegment->m_job.m_count += 3;
		++SeTickRate::g_statTrailRows;  // not in the original: self test
		m_emitsSinceRow = 0;
		m_alphaSlope = 0.0f;
		m_startAlpha = m_lastAlpha;
	}
	m_lastAlpha = alpha;
	if (m_pCurrentSegment != 0)
	{
		WaterTrailSegment_AddRow(m_pCurrentSegment, &left, &right, &centre);
	}
}

// the segments whose newest points have outlived the trail go back to the pool
void WaterTrail::OnUpdate(void*)
{
	WaterTrailSegment* previous = 0;
	WaterTrailSegment* segment = m_pFirstSegment;
	while (segment != 0)
	{
		WaterTrailSegment* const next = segment->m_pNext;
		const SlSimdMath::SlVec age = SlSimdMath::SlVec(g_Water_RenderTime) - segment->m_positions[segment->m_job.m_count - 1];
		const int expired = SlSimdMath::MoveMask(SlSimdMath::CmpLe(g_WaterTrail_SegmentLife, age));
		if (((~(expired >> 3)) & 1) != 0)
		{
			previous = segment;
		}
		else
		{
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				m_pFirstSegment = next;
			}
			if (m_pCurrentSegment == segment)
			{
				m_pCurrentSegment = 0;
			}
			WaterTrailPool_PushFree(segment);
		}
		segment = next;
	}
}

// a segment's ribbon written out: indices for its quads, then a vertex for each point
void WaterTrail_FillSegment(WaterTrailVertex* vertices, WaterTrailSegment* segment, unsigned int* vertexCursor, unsigned int* baseVertex, unsigned int* indexCursor, unsigned short* indices)
{
	using namespace SlSimdMath;
	if (indices == 0 || vertices == 0)
	{
		return;
	}
	if (*indexCursor + (segment->m_job.m_count * 3 - 9) * 4 >= 12276)
	{
		SlDebugPrintfNoLevel("Trail Index Buffer Overflow\n");
		return;
	}
	const unsigned int firstVertex = *vertexCursor;
	if (segment->m_job.m_count + firstVertex >= 3072)
	{
		SlDebugPrintfNoLevel("Trail Vertex Buffer Overflow\n");
		return;
	}
	WaterTrailVertex* vertex = vertices + firstVertex;
	const SlVec frameTime = SlVec(g_Water_RenderTime) + SlVec::Splat(WaterTrail_FrameOffset());
	segment->m_job.m_pPositions = reinterpret_cast<__m128*>(reinterpret_cast<unsigned int>(_alloca(784)) + 0xF & ~0xFu);
	segment->m_job.m_pBulges = reinterpret_cast<__m128*>(reinterpret_cast<unsigned int>(_alloca(784)) + 0xF & ~0xFu);
	memset(segment->m_job.m_pBulges, 0, 768);

	for (unsigned int row = 0; row < segment->m_job.m_count; row += 3)
	{
		const SlVec age = frameTime - SplatW(SlVec(segment->m_positions[row + 1]));
		const SlVec spread = SplatX(Min(age * g_WaterTrail_SpreadRate + g_WaterTrail_SpreadStart, SlVec(g_SlVector4_One)));
		segment->m_job.m_pPositions[row] = ((SlVec(segment->m_colours[row]) - segment->m_colours[row + 1]) * spread + segment->m_colours[row + 1]).m;
		segment->m_job.m_pPositions[row + 1] = SlVec(segment->m_colours[row + 1]).m;
		segment->m_job.m_pPositions[row + 2] = ((SlVec(segment->m_colours[row + 2]) - segment->m_colours[row + 1]) * spread + segment->m_colours[row + 1]).m;
	}

	const __m128* const faded = segment->m_job.m_pPositions;
	__m128 low = _mm_min_ps(faded[0], faded[2]);
	__m128 high = _mm_max_ps(faded[0], faded[2]);
	low = _mm_min_ps(low, faded[segment->m_job.m_count - 3]);
	high = _mm_max_ps(high, faded[segment->m_job.m_count - 3]);
	low = _mm_min_ps(low, faded[segment->m_job.m_count - 1]);
	high = _mm_max_ps(high, faded[segment->m_job.m_count - 1]);
	const __m128 half = _mm_set1_ps(0.5f);
	segment->m_job.m_cullSphere = _mm_mul_ps(_mm_shuffle_ps(_mm_unpacklo_ps(low, _mm_setzero_ps()), low, 0xE4), half);
	const __m128 flatHigh = _mm_shuffle_ps(_mm_unpacklo_ps(high, _mm_setzero_ps()), high, 0xE4);
	segment->m_job.m_cullSphere = _mm_add_ps(_mm_mul_ps(flatHigh, half), segment->m_job.m_cullSphere);
	const float radius = Dot3(flatHigh, flatHigh).X();
	const __m128 radii = _mm_set1_ps(radius);
	segment->m_job.m_cullSphere = _mm_shuffle_ps(segment->m_job.m_cullSphere, _mm_unpackhi_ps(segment->m_job.m_cullSphere, radii), 0x44);

	for (Water13Splash* splash = segment->m_pSimulation->GetRenderable()->m_pSplash; splash != 0; splash = splash->m_pNextRendered)
	{
		splash->Apply(segment->m_job);
	}

	for (unsigned int quads = segment->m_job.m_count - 3; quads != 0; quads -= 3)
	{
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 4);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 1);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 4);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 2);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 1);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 4);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 3);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 4);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 5);
		++*indexCursor;
		indices[*indexCursor] = static_cast<unsigned short>(*baseVertex + 2);
		++*indexCursor;
		*baseVertex += 3;
	}
	*baseVertex += 3;
	*vertexCursor += segment->m_job.m_count;

	const SlMatrix4& matrix = segment->m_pSimulation->m_matrix;
	const __m128 ones = SlVec(g_SlVector4_One).m;
	const __m128 xzMask = _mm_castsi128_ps(_mm_set_epi32(0, -1, 0, -1));
	const __m128 yzMask = _mm_castsi128_ps(_mm_set_epi32(-1, 0, 0, -1));
	const __m128 highMask = _mm_castsi128_ps(_mm_set_epi32(-1, -1, 0, 0));
	int side = 1;
	for (unsigned int i = 0; i < segment->m_job.m_count; ++i)
	{
		const SlVec age = frameTime - SplatW(SlVec(segment->m_positions[i]));
		const SlVec spread = SplatX(Min(age * g_WaterTrail_SpreadRate + g_WaterTrail_SpreadStart, SlVec(g_SlVector4_One)));
		const __m128 place = (spread * (SlVec(segment->m_positions[i]) - segment->m_positions[i + side]) + segment->m_positions[i + side]).m;

		const __m128 bulge = segment->m_job.m_pBulges[i];
		const __m128 lengths = _mm_add_ps(_mm_mul_ps(bulge, bulge), ones);
		const __m128 roots = _mm_rsqrt_ps(lengths);
		const __m128 inverse = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(3.0f), _mm_mul_ps(_mm_mul_ps(roots, lengths), roots)), _mm_mul_ps(roots, _mm_set1_ps(0.5f)));
		const __m128 surface = _mm_mul_ps(_mm_xor_ps(_mm_and_ps(_mm_xor_ps(ones, bulge), xzMask), ones), _mm_shuffle_ps(inverse, inverse, 0xA0));
		const __m128 tangentA = _mm_andnot_ps(yzMask, _mm_shuffle_ps(surface, surface, 0x10));
		const __m128 tangentB = _mm_andnot_ps(highMask, _mm_shuffle_ps(surface, surface, 0xB));
		const __m128 tangentC = Cross3(tangentA, tangentB).m;

		const __m128 velocity = SlVec(segment->m_velocities[i]).m;
		const __m128 length = SlVec(segment->m_lengths[i]).m;
		const SlVec normal = ClearW(Normalise3(Cross3(length, velocity)));
		const __m128 worldNormal = Transform(normal, matrix).m;
		const __m128 worldVelocity = Transform(ClearW(velocity), matrix).m;
		const __m128 worldLength = Transform(ClearW(length), matrix).m;
		const __m128 outA = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(tangentA, tangentA, 0), worldNormal),
			_mm_mul_ps(_mm_shuffle_ps(tangentA, tangentA, 0x55), worldVelocity)),
			_mm_mul_ps(_mm_shuffle_ps(tangentA, tangentA, 0xAA), worldLength));
		const __m128 outC = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(tangentC, tangentC, 0), worldNormal),
			_mm_mul_ps(_mm_shuffle_ps(tangentC, tangentC, 0x55), worldVelocity)),
			_mm_mul_ps(_mm_shuffle_ps(tangentC, tangentC, 0xAA), worldLength));

		const __m128 raised = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(bulge, bulge, 0x55), velocity), place);
		const SlVec world = TransformPoint(raised, matrix);

		__declspec(align(16)) float position[4];
		__declspec(align(16)) float tangent[4];
		__declspec(align(16)) float bitangent[4];
		SetW(world, place).Store(position);
		SetW(outC, velocity).Store(tangent);
		SetW(outA, length).Store(bitangent);
		vertex->m_position[0] = position[0];
		vertex->m_position[1] = position[1];
		vertex->m_position[2] = position[2];
		vertex->m_position[3] = position[3];
		vertex->m_tangent[0] = tangent[0];
		vertex->m_tangent[1] = tangent[1];
		vertex->m_tangent[2] = tangent[2];
		vertex->m_tangent[3] = tangent[3];
		vertex->m_bitangent[0] = bitangent[0];
		vertex->m_bitangent[1] = bitangent[1];
		vertex->m_bitangent[2] = bitangent[2];
		vertex->m_bitangent[3] = bitangent[3];
		vertex->m_extra[0] = segment->m_extras[i].X();
		vertex->m_extra[1] = segment->m_extras[i].Y();
		vertex->m_extra[2] = segment->m_extras[i].Z();
		vertex->m_extra[3] = segment->m_extras[i].W();
		++vertex;
		if (--side < -1)
		{
			side = 1;
		}
	}
}

// Not from the original game: a box in the water's space taken to the world's and added to another. The scene culls
// the trail by a sphere in the world (the node's matrix is the identity); the original gave it the water's space, so on
// water placed away from the origin a trail was drawn or not by whether some other place was in view.
static void WaterTrail_GrowBounds(__m128& low, __m128& high, const SlSimdMath::SlVec& boxLow, const SlSimdMath::SlVec& boxHigh, const SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	const SlVec half = SlVec::Splat(0.5f);
	const SlVec centre = TransformPoint((boxLow + boxHigh) * half, matrix);
	const SlVec size = (boxHigh - boxLow) * half;
	const SlVec reach = SplatX(size) * Abs(SlVec(matrix.row[0])) + SplatY(size) * Abs(SlVec(matrix.row[1])) + SplatZ(size) * Abs(SlVec(matrix.row[2]));
	low = Min(centre - reach, low).m;
	high = Max(centre + reach, high).m;
}

// every segment of a trail written out, and its node's sphere made to enclose them
void WaterTrail_Fill(WaterTrail* trail, unsigned int* vertexCursor, unsigned int* indexCursor, WaterTrailVertex* vertices, unsigned short* indices)
{
	WaterTrailSegment* segment = trail->m_pFirstSegment;
	if (segment == 0)
	{
		return;
	}
	__m128 low = _mm_set_ss(10000000.0f);
	low = _mm_shuffle_ps(low, low, 0);
	__m128 high = _mm_set_ss(-10000000.0f);
	high = _mm_shuffle_ps(high, high, 0);
	unsigned int baseVertex = 0;
	// Not from the original game: uncapped, the newest cross-section (laid at each tick that emits while the boat
	// lays it) is carried along the trail's last stretch by the frame's offset for this build only (back towards the
	// row before it when the frame is behind the newest tick), its time with it, so that the trail's head stays on
	// the drawn boat at the age the original gave it instead of jumping at each tick.
	WaterTrailSegment* const head = trail->m_pCurrentSegment;
	SlSimdMath::SlVector4 savedHead[3];
	bool pinned = false;
	const float frameOffset = WaterTrail_FrameOffset();
	if (head != 0 && frameOffset != 0.0f && head->m_job.m_count >= 6)
	{
		using namespace SlSimdMath;
		const unsigned int row = head->m_job.m_count - 3;
		const SlVec newest(head->m_positions[row + 1]);
		const SlVec before(head->m_positions[row - 2]);
		const float newestTime = newest.W();
		const float span = newestTime - before.W();
		// laid within the last two ticks (not a trail the boat has left) and after the row before it
		if (g_Water_RenderTime[0] - newestTime < SeTickRate::kMaxFrameOffset && span > 0.001f)
		{
			const float carry = SeTickRate::ClampFrameOffset(frameOffset);
			const SlVec move = ClearW(newest - before) * SlVec::Splat(carry / span) + SetW(SlVec::Zero(), SlVec::Splat(carry));
			for (unsigned int i = 0; i < 3; ++i)
			{
				savedHead[i] = head->m_positions[row + i];
				(SlVec(head->m_positions[row + i]) + move).Store(head->m_positions[row + i]);
			}
			pinned = true;
		}
	}
	do
	{
		WaterTrail_FillSegment(vertices, segment, vertexCursor, &baseVertex, indexCursor, indices);
		WaterTrail_GrowBounds(low, high, SlSimdMath::SlVec(segment->m_boundsMin), SlSimdMath::SlVec(segment->m_boundsMax), segment->m_pSimulation->m_matrix);
		segment = segment->m_pNext;
	} while (segment != 0);
	if (pinned)
	{
		const unsigned int row = head->m_job.m_count - 3;
		for (unsigned int i = 0; i < 3; ++i)
		{
			const SlSimdMath::SlVec point(head->m_positions[row + i]);
			WaterTrail_GrowBounds(low, high, point, point, head->m_pSimulation->m_matrix);
			head->m_positions[row + i] = savedHead[i];
		}
	}
	WaterRenderNode* const node = trail->m_node.operator->();
	const __m128 half = _mm_set1_ps(0.5f);
	const __m128 centre = _mm_mul_ps(_mm_add_ps(low, high), half);
	const __m128 radius = _mm_sqrt_ss(_mm_set_ss(SlSimdMath::LengthSq3(_mm_mul_ps(_mm_sub_ps(high, low), half)).X()));
	SlSimdMath::SetW(centre, SlSimdMath::SplatX(radius)).Store(node->m_boundingSphere);
	node->UpdateCullSphere();
}

// a boat's update task: its data follows the callback
WaterTrailEmitData* WaterTrail_AllocEmit(WaterManager* manager, WaterTrail* trail)
{
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(manager->AllocTask(384));
	ClassWaterCallback< WaterTrail>* const callback = new (header + 1) ClassWaterCallback< WaterTrail>(trail, &WaterTrail::OnEmit);
	header->m_dataOffset = 16;
	header->m_size = 384;
	return reinterpret_cast<WaterTrailEmitData*>(reinterpret_cast<ClassWaterCallbackSlot*>(callback) + 1);
}

// the boat's state and its hull corners' water samples sent to the render thread
void WaterTrail::Update(const BoatPhysics* boat, float)
{
	if (!m_emitting)
	{
		return;
	}
	WaterTrailEmitData* const data = WaterTrail_AllocEmit(WaterManager::ms_pSE_RTTI_SINGLETON, this);
	const int state = boat->m_pInAir->m_state;
	const BoatBuoyancy* const buoyancy = boat->m_pBuoyancy;
	// not in the original: emits at every tick with the world's effects (GameEffectBoat::Update)
	data->m_emitsPerTick = SeTickRate::PartFast(SeTickRate::kPart_World) ? SeTickRate::TicksPerBaseTick() : 1;
	// the water's time the physics steps moved on since the manager last handed it to the render thread (its task
	// runs before or after this one in the order they were queued: OnEmit; with the manager at every tick, the
	// tick's own step when the emit comes before the manager's update, else none)
	data->m_timeAhead = data->m_emitsPerTick > 1 ? WaterManager::ms_pSE_RTTI_SINGLETON->m_time[0] : 0.0f;
	data->m_active = (state == BoatInAir::kState_OnWater || state == BoatInAir::kState_Submerged);
	const __m128 side = _mm_mul_ps(SlSimdMath::Normalise3(SlSimdMath::SlVec(boat->m_velocity.m_linear).m).m, SlSimdMath::SlVec(boat->m_shapeTransform.row[0]).m);
	data->m_sideSpeed = _mm_cvtss_f32(_mm_add_ss(_mm_shuffle_ps(side, side, 0xAA), _mm_add_ss(_mm_shuffle_ps(side, side, 0x55), side)));
	data->m_speed = boat->m_speed;
	data->m_foam = buoyancy->m_submergedRatio;
	{
		const BoatBuoyancyTestCorners& corner = buoyancy->m_corners[0];
		const WaterSurfaceSample* const sample = corner.m_water.m_pSample;
		data->m_nearLeft.m_centre = sample->m_point.m_centre;
		data->m_nearLeft.m_normal = sample->m_point.m_normal;
		data->m_nearLeft.m_axis = sample->m_point.m_axis;
		data->m_nearLeft.m_position = sample->m_point.m_position;
		data->m_nearLeft.m_lighting = sample->m_point.m_lighting;
		data->m_pSimulation = sample->m_pSimulation;
		if (corner.m_water.m_found == 0 || data->m_pSimulation != sample->m_pSimulation)
		{
			data->m_active = 0;
		}
	}
	{
		const BoatBuoyancyTestCorners& corner = buoyancy->m_corners[1];
		const WaterSurfaceSample* const sample = corner.m_water.m_pSample;
		data->m_nearRight.m_centre = sample->m_point.m_centre;
		data->m_nearRight.m_normal = sample->m_point.m_normal;
		data->m_nearRight.m_axis = sample->m_point.m_axis;
		data->m_nearRight.m_position = sample->m_point.m_position;
		data->m_nearRight.m_lighting = sample->m_point.m_lighting;
		if (corner.m_water.m_found == 0 || data->m_pSimulation != sample->m_pSimulation)
		{
			data->m_active = 0;
		}
	}
	{
		const BoatBuoyancyTestCorners& corner = buoyancy->m_corners[2];
		const WaterSurfaceSample* const sample = corner.m_water.m_pSample;
		data->m_farLeft.m_centre = sample->m_point.m_centre;
		data->m_farLeft.m_normal = sample->m_point.m_normal;
		data->m_farLeft.m_axis = sample->m_point.m_axis;
		data->m_farLeft.m_position = sample->m_point.m_position;
		data->m_farLeft.m_lighting = sample->m_point.m_lighting;
		if (corner.m_water.m_found == 0 || data->m_pSimulation != sample->m_pSimulation)
		{
			data->m_active = 0;
		}
	}
	{
		const BoatBuoyancyTestCorners& corner = buoyancy->m_corners[3];
		const WaterSurfaceSample* const sample = corner.m_water.m_pSample;
		data->m_farRight.m_centre = sample->m_point.m_centre;
		data->m_farRight.m_normal = sample->m_point.m_normal;
		data->m_farRight.m_axis = sample->m_point.m_axis;
		data->m_farRight.m_position = sample->m_point.m_position;
		data->m_farRight.m_lighting = sample->m_point.m_lighting;
		if (corner.m_water.m_found == 0 || data->m_pSimulation != sample->m_pSimulation)
		{
			data->m_active = 0;
		}
	}
	if (data->m_pSimulation == 0)
	{
		data->m_active = 0;
	}
}

// a water trail back on the free list
void WaterTrailPool_PushFree(WaterTrailSegment* segment)
{
	segment->m_pNext = g_WaterTrailPool_FreeList;
	g_WaterTrailPool_FreeList = segment;
}

// a water trail off the free list, its bounds reset; none when it is empty
WaterTrailSegment* WaterTrailPool_PopFree(Water13Simulation* simulation)
{
	WaterTrailSegment* const segment = g_WaterTrailPool_FreeList;
	if (segment == 0)
	{
		return 0;
	}
	g_WaterTrailPool_FreeList = segment->m_pNext;
	segment->Reset(simulation);
	return segment;
}

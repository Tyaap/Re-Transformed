// A boat's shadow on the water. Showing, hiding, updating and destroying it are done on the render
// thread: the game side only queues the tasks. Update samples the water under the four corners
// of the quad; the shadow fades with the depth of the water there, and the render thread gets
// the corners and the sphere around them.
#include "BoatShadow.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "Racer.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlSampler.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "Libraries/Water/PcDx9/WaterRenderHelper_Platform.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SlRender/Common/SlMaterial2.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>
#include <stdlib.h>
#include <new>
#include <stdio.h>
#include <string.h>

namespace
{
	// a shown shadow's scene object is drawn on every water layer, a hidden one on none
	const unsigned int kShadowLayers = 0x4000003F;

	// one vertex of the quad
	struct BoatShadowVertex
	{
		float m_x, m_y, m_z, m_w;   // the position is four plain floats
		float m_u;
		float m_v;
	};
}

// The resources every shadow shares.
int g_BoatShadow_StaticDataCount;  // 0x00C54F10
SlResPtr<SlVertexDeclaration> BoatShadowRenderable::sm_pVertexDeclaration;  // 0x00C54F54
SlResPtr<SlIndexStream> BoatShadowRenderable::sm_pIndexStream;  // 0x00C54F58
SlResPtr<SlMaterial2> g_BoatShadow_SharedMaterial;  // 0x00C54F5C

void BoatShadowRenderable::UpdateVertices(SlRenderContext& context, const SlSimdMath::SlVector4* corners)
{
	m_buffer = 1 - m_buffer;
	SlVertexStream* const stream = m_streams[m_buffer].Get();
	SlVertexStreamLockResult lock;
	lock.stride = stream->m_stride;
	stream->m_platform.Lock(context, 0, 96, &lock);
	BoatShadowVertex* const vertices = static_cast<BoatShadowVertex*>(lock.data);
	if (vertices != 0)
	{
		vertices[0].m_x = corners[0].X();
		vertices[0].m_y = corners[0].Y();
		vertices[0].m_z = corners[0].Z();
		vertices[0].m_w = corners[0].W();
		vertices[0].m_u = 0.0f;
		vertices[0].m_v = 1.0f;
		vertices[1].m_x = corners[1].X();
		vertices[1].m_y = corners[1].Y();
		vertices[1].m_z = corners[1].Z();
		vertices[1].m_w = corners[1].W();
		vertices[1].m_u = 1.0f;
		vertices[1].m_v = 1.0f;
		vertices[2].m_x = corners[2].X();
		vertices[2].m_y = corners[2].Y();
		vertices[2].m_z = corners[2].Z();
		vertices[2].m_w = corners[2].W();
		vertices[2].m_u = 0.0f;
		vertices[2].m_v = 0.0f;
		vertices[3].m_x = corners[3].X();
		vertices[3].m_y = corners[3].Y();
		vertices[3].m_z = corners[3].Z();
		vertices[3].m_w = corners[3].W();
		vertices[3].m_u = 1.0f;
		vertices[3].m_v = 0.0f;
	}
	m_streams[m_buffer].Get()->m_platform.Unlock(context);
}

// With a material, its first render state (when it has any) is pushed, the material set, the
// shared vertex declaration and the current vertex stream set with the shared index stream, its
// triangles drawn, then everything unset.
void BoatShadowRenderable::Render(SlRenderContext& context, unsigned int)
{
	if (m_material.Get() == 0)
	{
		return;
	}
	// not in the original: the quad is laid at the update's boat and water; each corner is drawn moved on by its own
	// move between the last two updates, by how far the frame is past the last. The move goes into the corners
	// themselves: the shadow's shader takes them as world positions and ignores the world matrix
	const float offset = SeTickRate::FrameOffsetSince(m_lastTick);
	const float shift = m_moveTicks != 0
		? SeTickRate::ClampFrameOffset(offset) * static_cast<float>(SeTickRate::g_rate) / static_cast<float>(m_moveTicks) : 0.0f;
	if (m_written == 0 || m_writtenShift != shift)
	{
		using SlSimdMath::SlVec;
		SlSimdMath::SlVector4 corners[4];
		for (unsigned int i = 0; i < 4; ++i)
		{
			const SlVec corner = SlVec(m_corners[i]) + SlVec(m_cornerMoves[i]) * SlVec::Splat(shift);
			SlSimdMath::SetW(corner, SlSimdMath::Max(SlSimdMath::Min(SlSimdMath::SplatW(corner), SlVec(g_SlVector4_One)), SlVec::Zero())).Store(corners[i]);
		}
		UpdateVertices(context, corners);
		m_written = 1;
		m_writtenShift = shift;
	}
	SlRenderState* const state = m_material->m_stateCount != 0 ? m_material->m_pStates : 0;
	// not in the original: the tests of the state (a material may have none)
	if (state != 0)
	{
		SlRenderStateManager::PushState(context, *state, 1);
	}
	m_material->Set(context, 0, 0);
	BoatShadowRenderable::sm_pVertexDeclaration->m_platform.Set(context);
	m_streams[m_buffer]->m_platform.Set(context, 0, BoatShadowRenderable::sm_pVertexDeclaration, 0);
	BoatShadowRenderable::sm_pIndexStream->m_platform.Set(context);
	WaterRenderHelper_Platform::RenderTriangleList(context, BoatShadowRenderable::sm_pIndexStream->m_indexCount, BoatShadowRenderable::sm_pIndexStream.Get());
	m_material->Unset(context);
	if (state != 0)
	{
		SlRenderStateManager::PopState(context, 0);
	}
}

// The scene object.
template <class T>
int WaterSceneObject<T>::Id() const
{
	return ClassId();
}

template <class T>
int WaterSceneObject<T>::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(WaterSceneObject::Id()))
	{
		return 1;
	}
	if (id == static_cast<unsigned int>(SlSceneEntity::ClassId()))
	{
		return 1;
	}
	return SlSceneObject::Is(id) != 0;
}

template <class T>
void WaterSceneObject<T>::Process(SlRenderContext& context, unsigned int flags, unsigned int, unsigned int)
{
	if (m_renderable.Get() != 0)
	{
		SlModelLibrary::SetWorldMatrix(context, m_matrix);
		m_renderable->Render(context, flags);
	}
}

template <class T>
void WaterSceneObject<T>::GatherRenderables(SlRenderContext&, unsigned int layers, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & layers) == 0)
	{
		return;
	}
	SlSceneSortEntry* const entry = list->Add();
	entry->m_depthKey = static_cast<float>(pass == 0 ? 1000010.0 : 999990.0);
	entry->m_key[1] = m_layer + 128;
	entry->m_pEntity = this;
	entry->m_data = 0;
}

template <class T>
SlSceneRef<WaterSceneObject<T> > WaterSceneObject<T>::Create()
{
	return SlSceneRef<WaterSceneObject<T> >(new (g_SlSceneAllocator.m_pAllocLow(sizeof(WaterSceneObject<T>), 16)) WaterSceneObject<T>());
}

template <class T>
void WaterSceneObject<T>::SetRenderable(const SlResPtr<T>& renderable)
{
	m_renderable = renderable;
	if (m_renderable.Get() != 0)
	{
		m_passFlags = renderable->m_passFlags;
		SlCullSphere sphere;
		SlSimdMath::SlVec(SlSimdMath::cZero).Store(sphere.m_sphere);
		sphere.Set(renderable->m_bounds);
		m_boundingSphere = sphere.m_sphere;
		UpdateCullSphere();
	}
}

// The shadow interface's destructor has nothing to do.
VehicleShadow::~VehicleShadow()
{
}

// The shadow.
inline BoatShadowUpdate::BoatShadowUpdate()
{
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(m_sphere.m_sphere);
}

void BoatShadow::OnUpdate(SlRenderContext&, void* payload)
{
	const BoatShadowUpdate* const update = static_cast<const BoatShadowUpdate*>(payload);
	// not in the original: the corners' moves over the last tick, for the frames drawn after it; none after a gap, or
	// over 3 units (a jump). The stream is filled when the quad is drawn (BoatShadowRenderable::Render)
	{
		using SlSimdMath::SlVec;
		BoatShadowRenderable* const renderable = m_pRenderable.Get();
		const unsigned int ticks = update->m_tick - renderable->m_lastTick;
		bool measured = renderable->m_hasCorners != 0 && update->m_follows != 0 && ticks != 0;
		for (unsigned int i = 0; i < 4; ++i)
		{
			const SlVec move = SlVec(update->m_corners[i]) - SlVec(renderable->m_corners[i]);
			measured = measured && SlSimdMath::LengthSq3(move).X() < 9.0f;
			move.Store(renderable->m_cornerMoves[i]);
			renderable->m_corners[i] = update->m_corners[i];
		}
		renderable->m_moveTicks = measured ? ticks : 0u;
		renderable->m_lastTick = update->m_tick;
		renderable->m_hasCorners = 1;
		renderable->m_written = 0;
	}
	m_pSceneObject->m_boundingSphere = update->m_sphere.m_sphere;
	m_pSceneObject->UpdateCullSphere();
}

void BoatShadow::OnShow(SlRenderContext&, void*)
{
	if (!m_visible)
	{
		SlSceneEntity* const object = m_pSceneObject.Get();
		m_visible = true;
		object->SetLayerMask(kShadowLayers);
	}
}

void BoatShadow::OnHide(SlRenderContext&, void*)
{
	if (m_visible)
	{
		m_visible = false;
		SlSceneEntity* const object = m_pSceneObject.Get();
		object->SetLayerMask(0);
	}
}

void BoatShadowRenderable::OnDestroyStaticData(SlRenderContext&, void*)
{
	if (--g_BoatShadow_StaticDataCount == 0)
	{
		BoatShadowRenderable::sm_pVertexDeclaration = SlResPtr<SlVertexDeclaration>();
		BoatShadowRenderable::sm_pIndexStream = SlResPtr<SlIndexStream>();
		g_BoatShadow_SharedMaterial = SlResPtr<SlMaterial2>();
	}
}

// The renderable.
BoatShadowRenderable::BoatShadowRenderable()
	: m_passFlags(4), m_buffer(0), m_hasCorners(0), m_lastTick(0), m_moveTicks(0), m_written(0), m_writtenShift(0.0f)
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlSimdMath::SlVec::Zero().Store(m_corners[i]);
		SlSimdMath::SlVec::Zero().Store(m_cornerMoves[i]);
	}
}

// Places the quad under the boat: when the water is found under all four corners, the render
// thread gets the points on the surface, each with how strong the shadow is there (fading out
// with the water's depth, and above the water beyond three units); otherwise the shadow is not
// drawn.
void BoatShadow::Update(const SlSimdMath::SlMatrix4& matrix)
{
	if (!m_visible)
	{
		m_follows = false;
		return;
	}
	using SlSimdMath::SlVec;
	SlSimdMath::SlVector4 points[4];
	const SlVec axisX(matrix.row[0]);
	const SlVec axisY(matrix.row[1]);
	const SlVec axisZ(matrix.row[2]);
	const SlVec origin(matrix.row[3]);
	const SlSimdMath::SlVec corner0(m_corners[0]);
	(origin + axisZ * SlSimdMath::SplatZ(corner0) + (axisX * SlSimdMath::SplatX(corner0) + axisY * SlSimdMath::SplatY(corner0))).Store(points[0]);
	const SlSimdMath::SlVec corner1(m_corners[1]);
	(origin + axisZ * SlSimdMath::SplatZ(corner1) + (axisX * SlSimdMath::SplatX(corner1) + axisY * SlSimdMath::SplatY(corner1))).Store(points[1]);
	const SlSimdMath::SlVec corner2(m_corners[2]);
	(origin + axisZ * SlSimdMath::SplatZ(corner2) + (axisX * SlSimdMath::SplatX(corner2) + axisY * SlSimdMath::SplatY(corner2))).Store(points[2]);
	const SlSimdMath::SlVec corner3(m_corners[3]);
	(origin + axisZ * SlSimdMath::SplatZ(corner3) + (axisX * SlSimdMath::SplatX(corner3) + axisY * SlSimdMath::SplatY(corner3))).Store(points[3]);
	const SlSimdMath::SlSimdFloat depths[4] = { SlSimdMath::SlSimdFloat(3.0f),SlSimdMath::SlSimdFloat(3.0f),
												  SlSimdMath::SlSimdFloat(3.0f),SlSimdMath::SlSimdFloat(3.0f) };
	WaterSurfaceProperties first(1);
	WaterSurfaceProperties second(1);
	WaterSurfaceProperties third(1);
	WaterSurfaceProperties fourth(1);
	WaterSurfaceProperties* properties[4] = { &first, &second, &third, &fourth };
	Racer::GetWaterProperties2(points, depths, properties, 4);
	WaterSceneObject<BoatShadowRenderable>* const object = m_pSceneObject.Get();
	if ((first.m_found & second.m_found & third.m_found & fourth.m_found) == 0)
	{
		object->SetLayerMask(0);
		m_follows = false;
		return;
	}
	BoatShadowUpdate* const update = SeQueueMemberRenderCommand<BoatShadow, BoatShadowUpdate>(this, &BoatShadow::OnUpdate);
	update->m_follows = m_follows ? 1u : 0u;
	update->m_tick = SeTickRate::g_simTick;
	m_follows = true;
	float strengths[4];
	for (unsigned int i = 0; i < 4; ++i)
	{
		float strength;
		if (properties[i]->m_depth > 0.0f)
		{
			float fade = properties[i]->m_depth * 2.0f;
			fade = fade < 0.0f ? 0.0f : (fade > 1.0f ? 1.0f : fade);
			strength = 1.0f - fade;
		}
		else
		{
			const float height = -properties[i]->m_depth;
			if (height > 3.0f)
			{
				float fade = static_cast<float>(height - 3.0f) / 3.0f;
				fade = fade < 0.0f ? 0.0f : (fade > 1.0f ? 1.0f : fade);
				strength = 1.0f - fade;
			}
			else
			{
				strength = 1.0f;
			}
		}
		strengths[i] = strength;
	}
	static const __m128 s_lift = { 0.1f, 0.1f, 0.1f, 0.1f };
	const SlVec a = SlVec(first.m_surfaceNormal) * SlVec(s_lift) + SlVec(first.m_surface);
	const SlVec b = SlVec(second.m_surfaceNormal) * SlVec(s_lift) + SlVec(second.m_surface);
	const SlVec c = SlVec(third.m_surfaceNormal) * SlVec(s_lift) + SlVec(third.m_surface);
	const SlVec d = SlVec(fourth.m_surfaceNormal) * SlVec(s_lift) + SlVec(fourth.m_surface);
	SlSimdMath::SetW(a, SlVec::Splat(strengths[0])).Store(update->m_corners[0]);
	SlSimdMath::SetW(b, SlVec::Splat(strengths[1])).Store(update->m_corners[1]);
	SlSimdMath::SetW(c, SlVec::Splat(strengths[2])).Store(update->m_corners[2]);
	SlSimdMath::SetW(d, SlVec::Splat(strengths[3])).Store(update->m_corners[3]);
	const SlAABB_MinMax box(SlSimdMath::Min(SlSimdMath::Min(a, b), SlSimdMath::Min(c, d)),
		SlSimdMath::Max(SlSimdMath::Max(a, b), SlSimdMath::Max(c, d)));
	update->m_sphere.Set(box);
	RenderCommand_Submit(update);
	object->SetLayerMask(kShadowLayers);
}

void BoatShadow::Show()
{
	m_follows = false;
	SlRenderer::AddRenderTask(this, &BoatShadow::OnShow, 0, 0);
}

void BoatShadow::Hide()
{
	SlRenderer::AddRenderTask(this, &BoatShadow::OnHide, 0, 0);
}

void BoatShadowRenderable::OnCreateStaticData(SlRenderContext& context, void*)
{
	if (g_BoatShadow_StaticDataCount == 0)
	{
		BoatShadowRenderable::sm_pVertexDeclaration = SlVertexDeclaration_Create();
		SlVertexElement* const elements = BoatShadowRenderable::sm_pVertexDeclaration->SetNumElements(context, 2);
		elements[0].Set(0, 0, SlVertexElementType_Float, 4, SlVertexElementUsage_Position);
		elements[1].Set(0, 16, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
		BoatShadowRenderable::sm_pVertexDeclaration->Create(context);

		SlIndexStreamCreationParams params;
		params.indexCount = 6;
		BoatShadowRenderable::sm_pIndexStream = SlIndexStream_Create();
		BoatShadowRenderable::sm_pIndexStream->Create(context, &params);
		SlIndexStreamLockResult lock;
		lock.indexSize = BoatShadowRenderable::sm_pIndexStream->m_indexSize;
		BoatShadowRenderable::sm_pIndexStream->m_platform.Lock(context, 0, 12, &lock);
		unsigned short* const indices = static_cast<unsigned short*>(lock.data);
		indices[0] = 0;
		indices[1] = 1;
		indices[2] = 2;
		indices[3] = 2;
		indices[4] = 1;
		indices[5] = 3;
		BoatShadowRenderable::sm_pIndexStream->m_platform.Unlock(context);
	}
	++g_BoatShadow_StaticDataCount;
}

SlResPtr<BoatShadowRenderable> BoatShadowRenderable::Allocate()
{
	return SlResPtr<BoatShadowRenderable>(new (g_SlRenderAllocator.Alloc(sizeof(BoatShadowRenderable), 16)) BoatShadowRenderable());
}

BoatShadow::~BoatShadow()
{
	if (m_pSceneObject.Get() != 0)
	{
		m_pSceneObject = SlSceneRef<WaterSceneObject<BoatShadowRenderable> >();
	}
	if (m_pRenderable.Get() != 0)
	{
		m_pRenderable = SlResPtr<BoatShadowRenderable>();
	}
	SlRenderer::QueueFunctionTask(&BoatShadowRenderable::OnDestroyStaticData, 0, 0);
}

void BoatShadow::OnDestroy(SlRenderContext&, void*)
{
	{
		const SlSceneRef<SlSceneEntity> removed(m_pSceneObject.Get());
		SeWindowManager::ms_pSceneManager->RemoveEntity(removed);
	}
	m_pSceneObject->SetRenderable(SlResPtr<BoatShadowRenderable>());
	delete this;
}

void BoatShadow::Destroy()
{
	SlRenderer::AddRenderTask(this, &BoatShadow::OnDestroy, 0, 0);
}

void BoatShadowRenderable::Create(SlRenderContext& context, const SlResPtr<SlModel>& model)
{
	SlVertexStreamCreationParams params;
	params.vertexCount = 4;
	params.stride = BoatShadowRenderable::sm_pVertexDeclaration->GetStreamStride(0);
	for (int i = 0; i < 2; ++i)
	{
		m_streams[i] = SlVertexStream_Create();
		m_streams[i]->Create(context, &params);
	}
	if (g_BoatShadow_SharedMaterial.Get() == 0)
	{
		g_BoatShadow_SharedMaterial = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			SlStringIdHash<26>::Calc("boatshadowshader.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		if (g_BoatShadow_SharedMaterial.Get() == 0)
		{
			return;
		}
	}
	m_material = SlMaterial2_Allocate();
	m_material->Instance(context, g_BoatShadow_SharedMaterial);
	if (model.Get() != 0)
	{
		bool found = false;
		for (unsigned int i = 0; !found && i < model->m_materialCount; ++i)
		{
			const SlResPtr<SlMaterial2> material = model->GetMaterial(context, i);
			for (unsigned int j = 0; !found && j < material->m_samplerCount; ++j)
			{
				const SlResPtr<SlSampler> sampler = material->GetSampler(context, j);
				if (sampler.Get() != 0 && strstr(sampler->m_pName, "gAlbedoTexture") != 0 && sampler->m_texture.Get() != 0)
				{
					m_material->SetTexture(context, 0, &sampler->m_texture);
					found = true;
				}
			}
		}
		if (!found)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\BoatShadow.cpp", 0xFF);
			SlDebugPrintf(SlDebugLevel_Error, "BoatShadowRenderable::Create - Failed to find shadow texture in:\n");
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\BoatShadow.cpp", 256);
			SlDebugPrintf(SlDebugLevel_Error, "\t%s", model->m_pName);
		}
	}
	SlRenderState* const state = m_material->m_stateCount != 0 ? m_material->m_pStates : 0;
	if (state == 0)  // not in the original: the test
	{
		return;
	}
	state->m_masks[0] |= SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable;
	state->m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state->m_bits2.m_blendEnable = 0;
	state->m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	state->m_bits2.m_srcBlend = 0;
	state->m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state->m_bits2.m_destBlend = 0;
	state->m_bits.m_depthEnable = 1;
	state->m_bits2.m_depthEnable = 0;
	state->m_bits.m_depthWriteEnable = 0;
	state->m_bits2.m_depthWriteEnable = 0;
}

// Finds the character's shadow model, makes the quad from its extent (a unit quad without one)
// and puts the scene object in the scene.
void BoatShadow::OnCreate(SlRenderContext& context, void* payload)
{
	using SlSimdMath::SlVec;
	const char* const name = static_cast<const char*>(payload);
	char path[1024];
	sprintf_s(path, sizeof(path), "assets/default/characters/%s/scenes/%s_boat_shadow.mb:se_entity_%s_boat_shadow.model", name, name, name);
	const SlResPtr<SlModel> model = SlResourceDatabase::FindResourceByHash<SlModel>(FnvHashString(path),
		SlStringIdHash<8>::Calc("SlModel", kFnvOffsetBasis) >> 4, 1);
	if (model.Get() == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\BoatShadow.cpp", 502);
		SlDebugPrintf(SlDebugLevel_Error, "BoatShadow::OnCreate - Failed to find shadow model:\n");
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\BoatShadow.cpp", 503);
		SlDebugPrintf(SlDebugLevel_Error, "\t%s", path);
		const SlVec first = SlSimdMath::SlVec(g_SlVector4_ZAxis) - SlSimdMath::SlVec(g_SlVector4_XAxis);
		const SlVec second = SlSimdMath::SlVec(g_SlVector4_ZAxis) + SlSimdMath::SlVec(g_SlVector4_XAxis);
		first.Store(m_corners[0]);
		second.Store(m_corners[1]);
		(-first).Store(m_corners[3]);
		(-second).Store(m_corners[2]);
	}
	else
	{
		const SlVec extent(model->m_boxExtent);
		const SlVec alongX = extent * SlSimdMath::SlVec(g_SlVector4_XAxis);
		const SlVec alongZ = extent * SlSimdMath::SlVec(g_SlVector4_ZAxis);
		const SlVec first = alongZ - alongX;
		const SlVec second = alongZ + alongX;
		first.Store(m_corners[0]);
		second.Store(m_corners[1]);
		(-first).Store(m_corners[3]);
		(-second).Store(m_corners[2]);
	}
	m_pRenderable->Create(context, model);
	{
		const SlResPtr<BoatShadowRenderable> renderable = m_pRenderable;
		m_pSceneObject->SetRenderable(renderable);
	}
	WaterSceneObject<BoatShadowRenderable>* const object = m_pSceneObject.Get();
	const SlVec noSphere = SlSimdMath::SlVec(g_SlVector4_Zero);
	object->m_matrix.row[0] = g_SlMatrix4_Identity.row[0];
	object->m_matrix.row[1] = g_SlMatrix4_Identity.row[1];
	object->m_matrix.row[2] = g_SlMatrix4_Identity.row[2];
	object->m_matrix.row[3] = g_SlMatrix4_Identity.row[3];
	object->UpdateCullSphere();
	noSphere.Store(object->m_boundingSphere);
	object->UpdateCullSphere();
	object->SetLayerMask(0);
	const SlSceneRef<SlSceneEntity> added(object);
	SeWindowManager::ms_pSceneManager->AddEntity(added);
}

BoatShadow::BoatShadow(const char* name)
	: m_visible(false), m_follows(false)
{
	SlRenderer::QueueFunctionTask(&BoatShadowRenderable::OnCreateStaticData, 0, 0);
	m_pRenderable = BoatShadowRenderable::Allocate();
	{
		// assigned through a second reference
		const SlSceneRef<WaterSceneObject<BoatShadowRenderable> >& created = WaterSceneObject<BoatShadowRenderable>::Create();
		const SlSceneRef<WaterSceneObject<BoatShadowRenderable> > object(created);
		m_pSceneObject = object;
	}
	m_pSceneObject->SetLayerMask(0);
	m_pSceneObject->SetLayer(-61);

	// the name is copied after the command header, the call record after it
	const unsigned int length = static_cast<unsigned int>(strlen(name)) + 1;
	char* const payload = static_cast<char*>(SlRenderer::AllocRenderTask(this, &BoatShadow::OnCreate, length));
	strncpy_s(payload, length, name, length);
	RenderCommand_Submit(payload);
}

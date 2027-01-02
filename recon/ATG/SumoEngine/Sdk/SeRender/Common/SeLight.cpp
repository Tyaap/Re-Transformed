#include "SeCore/Common/SeRTTI.h"
#include "SeLightData.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlRender/Common/SlLight.h"
#include "SeShadow.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeWindow.h"
#include "SeLight.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeInterpolation.h"
#include <new>
#include <math.h>
#include <string.h>

// the argument block of the add and update tasks
struct LightTaskData
{
	unsigned int m_0;
	unsigned int m_4;
	unsigned int m_8;
	unsigned int m_C;
	float m_world[16]; // +0x10, 16-aligned
	SeLightData m_data; // +0x50
};

SlSceneRef<SlSceneLight> SlSceneLight_Create();  // 0x00548F40

// The library lights (SlLight, 0x80 bytes from the render allocator, counted): one per light type (1 ambient,
// 2 directional, 3 point, 4 spot) with its default parameters (four floats each).

SlResPtr<SlLight> SlLight_Create();  // 0x00549D90
SlResPtr<SlLight> SlLight_CreateAmbient();  // 0x00549EF0
SlResPtr<SlLight> SlLight_CreateDirectional();  // 0x00549F20
SlResPtr<SlLight> SlLight_CreatePoint();  // 0x00549F60
SlResPtr<SlLight> SlLight_CreateSpot();  // 0x00549FA0

void SlLight_SetRange(SlRenderContext& context, SlResPtr<SlLight>* light, float range);  // 0x00548BA0
void SlLight_UpdateSpotCone(SlResPtr<SlLight>* light);  // 0x00548C40
void SlLight_SetSpotAngle(SlRenderContext& context, SlResPtr<SlLight>* light, float angle);  // 0x00548ED0

namespace
{
	// the light types (SlLight_CreateAmbient / Directional / Point / Spot; Guessed: None).
	enum
	{
		kLightType_Ambient = 0,
		kLightType_Directional = 1,
		kLightType_Point = 2,
		kLightType_Spot = 3,
		kLightType_None = 6
	};

	// the default parameters
	static const SlSimdConst::Vec4 kDirectionalParams = { { 1.0f, 1.0f, 1.0f, 1.0f } };
	static const SlSimdConst::Vec4 kDirectionalParams2 = { { -1.0f, 1.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kPointParams = { { 1.0f, 10.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kPointParams2 = { { -2.0f, 1.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kSpotParams = { { 1.0f, 10.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kSpotParams2 = { { 0.0f, 0.4f, 1.0f, 0.0f } };
}

SeLightManager* SeLightManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A380
float g_DEBUG_LightScale = 1.0f;  // 0x00B063D4 (1.0)
float g_DEBUG_LightScale2 = 1.0f;  // 0x00B063D8 (1.0)

SE_RTTI* SeInstanceLightNode::GetSE_RTTI() const
{
	return &SeInstanceLightNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceLightNode::GetSE_RTTIPtr() const
{
	return &SeInstanceLightNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceLightNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceLightNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceLightNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceLightNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The light group flags are bits 15 .. 26 of the light data's first word, stored shifted left by
// three from the group mask.
void SeLightData::SetLightGroupFlags(unsigned int groups)
{
	m_lightFlags ^= ((groups << 3) ^ m_lightFlags) & 0x7FF8000;
}

SeInstanceLightNode::~SeInstanceLightNode()
{
}

SlSceneRef<SlSceneObject> SeInstanceLightNode::GetSlSceneObject()
{
	return m_sceneLight;
}

SE_RTTI* SeDefinitionLightNode::GetSE_RTTI() const
{
	return &SeDefinitionLightNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionLightNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionLightNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionLightNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionLightNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionLightNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionLightNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeLightData::SeLightData()
{
	m_innerAngle = 30.0f;
	m_libraryType = kLightType_None;
	m_lightFlags = kLightFlag_LayerLowMask;
	m_outerAngle = 60.0f;
	m_intensity = 1.0f;
	m_range = 0.5f;
	m_falloff = 5.0f;
	m_colour = SlColourf<0, 1, 2, 3>(1.0f, 1.0f, 1.0f, 1.0f);
	m_attenuation = 1.0f;
}

SeDefinitionLightNode::SeDefinitionLightNode()
{
}

// The definition light's destructor has nothing of its own to do.
SeDefinitionLightNode::~SeDefinitionLightNode()
{
}

// The point light's sphere round its own origin, the box that holds it and the falloff that is
// left of the range past the light's start.
void SlLight_SetRange(SlRenderContext& context, SlResPtr<SlLight>* light, float range)
{
	using namespace SlSimdMath;
	SlLight* const self = light->Get();
	const SlVec sphere(0.0f, 0.0f, 0.0f, range);
	sphere.Store(&self->m_boundingSphere.m_sphere.X());
	SlVector4 stored;
	sphere.Store(&stored.X());
	const float radius = stored.W();
	SetW(sphere, SlVec(1.0f, 1.0f, 1.0f, 1.0f)).Store(self->m_box.m_centre);
	SlVec::Splat(radius).Store(self->m_box.m_extent);
	AndNot(WMask(), SlVec(self->m_box.m_extent)).Store(self->m_box.m_extent);
	SlLight* const updated = light->Get();
	updated->m_params.Y() = range - updated->m_params.X();
}

void SlLight_UpdateSpotCone(SlResPtr<SlLight>* light)
{
	SlLight* const self = light->Get();
	const float sine = sin(self->m_spotAngle * 0.5f);
	const float range = self->m_params.Y() + self->m_params.X();
	const float lowerXY = -sine * range;
	const float upperXY = sine * range;
	const SlSimdMath::SlVec lower(lowerXY, lowerXY, 0.0f, 0.0f);
	const SlSimdMath::SlVec upper(upperXY, upperXY, range, 0.0f);
	const SlSimdMath::SlVec sum = upper + lower;
	sum.Store(self->m_box.m_centre);
	(sum * SlSimdMath::SlVec(0.5f, 0.5f, 0.5f, 0.5f)).Store(self->m_box.m_centre);
	(upper - lower).Store(self->m_box.m_extent);
	(SlSimdMath::SlVec(self->m_box.m_extent) * SlSimdMath::SlVec(0.5f, 0.5f, 0.5f, 0.5f)).Store(self->m_box.m_extent);
	light->Get()->m_boundingSphere.Set(light->Get()->m_box);
}

// Takes a light off the list: the last one moves into its place and the list's end lets go of it.
void SeLightManager::RemoveLight(SlRenderContext&, SeInstanceLightNode* light)
{
	for (unsigned int i = 0; i < m_lightCount; ++i)
	{
		if (m_lights[i].Get() == light)
		{
			m_lights[i] = m_lights[m_lightCount - 1];
			--m_lightCount;
			SeNodeRelease::Release(m_lights[m_lightCount]);
			return;
		}
	}
}

// render thread: an added light of a real type leaves the main window (ambient / directional) or
// the scene manager
void SeInstanceLightNode::OnRemoveFromSceneManagerTask(SlRenderContext& context, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0 || (m_libraryType & kLightFlag_TypeMask) == kLightType_None)
	{
		return;
	}
	const unsigned int type = m_lightFlags & kLightFlag_TypeMask;
	if (type == kLightType_Directional || type == kLightType_Ambient)
	{
		SeLightManager::ms_pSE_RTTI_SINGLETON->RemoveLight(context, this);
	}
	else
	{
		const SlSceneRef<SlSceneLight> light(m_sceneLight);
		SeWindowManager::ms_pSceneManager->RemoveLight(light);
	}
	ClearGraphFlags(SeInstanceNode::kGraphFlag_InScene);
}

// the outer cone's cosine and the reciprocal of the span to the inner one's
void SlLight_SetSpotAngle(SlRenderContext& context, SlResPtr<SlLight>* light, float angle)
{
	light->Get()->m_spotAngle = angle;
	SlLight* const self = light->Get();
	self->m_params2.X() = cos(self->m_spotAngle * 0.5f);
	self->m_params2.Y() = 1.0f / (cos(self->m_coneAngle * 0.5f) - self->m_params2.X());
	SlLight_UpdateSpotCone(light);
}

SlSceneRef<SlSceneLight> SlSceneLight_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneLight), 16);
	return SlSceneRef<SlSceneLight>(new (memory) SlSceneLight());
}

SeLightManager::SeLightManager()
{
	m_lightCount = 0;
	m_showRange = 1;
}

SE_RTTI* SeLightManager::GetSE_RTTI() const  // 0x00549040
{
	return &SeLightManager::m_SE_RTTI;
}

SE_RTTI* SeLightManager::GetSE_RTTIPtr() const
{
	return &SeLightManager::m_SE_RTTI;
}

SeManagerBase* SeLightManager::GetManager() const  // 0x00549050
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeLightManager::GetManagerListVisible()  // 0x00549070
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeLightManager::GetMetaFileSerialise() const  // 0x00549080
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeLightManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00549090
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59; the class's own override)
int SeLightManager::OnOpen()
{
	return 1;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62; the class's own override)
void SeLightManager::OnDeleteObjects()
{
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63; the class's own override)
void SeLightManager::OnClose()
{
}

// the scene light: no shadow map, all light groups, the node's light group
int SeInstanceLightNode::OnCreateObjects()
{
	// a copy of the returned reference is assigned (both released after the statement); the
	// member is read again for each field
	m_sceneLight = SlSceneRef<SlSceneLight>(SlSceneLight_Create().Get());
	m_sceneLight->SetLayerMask(0);
	m_sceneLight->SetWindowMask(SlSceneLayer_AllLights | SlSceneLayer_LightsExtra);
	m_sceneLight->SetDrawFlags(SlSceneLayer_Lights);
	m_sceneLight->m_passFlags = SlScenePass_Light;
	m_sceneLight->m_cell = m_group;
	return 1;
}

// The window about to draw hands the scene manager the switched on lights: up to eight of the first type and eight
// of the second.
void SeLightManager::SetViewportsLights(SlRenderContext& context, void*)
{
	SlSceneRef<SlSceneLight> firstType[8];
	SlSceneRef<SlSceneLight> secondType[8];
	unsigned int firstCount = 0;
	unsigned int secondCount = 0;
	for (unsigned int i = 0; i < m_lightCount; ++i)
	{
		SeInstanceLightNode* const light = m_lights[i].Get();
		if ((light->m_nodeFlags & SeNodeBaseFlag_RenderActive) == 0)
		{
			continue;
		}
		const unsigned int type = light->m_lightFlags & kLightFlag_TypeMask;
		if (type == kLightType_Ambient)
		{
			if (firstCount < 8)
			{
				firstType[firstCount] = SlSceneRef<SlSceneLight>(light->m_sceneLight);
				++firstCount;
			}
		}
		else if (type == kLightType_Directional)
		{
			if (secondCount < 8)
			{
				secondType[secondCount] = SlSceneRef<SlSceneLight>(light->m_sceneLight);
				++secondCount;
			}
		}
	}
	SeWindowManager::ms_pSceneManager->SetViewLights(&context, firstCount, firstType, secondCount, secondType);
}

// A new library light: no type, a black colour, and bounds that hold everything (a box of ten
// million each way round the origin, the sphere that holds it).
SlLight::SlLight()
{
	using namespace SlSimdMath;
	static const SlSimdConst::Vec4 kExtent = { { 10000000.0f, 10000000.0f, 10000000.0f, 0.0f } };
	m_type = SlLightType_None;
	SlVec(cWAxis).Store(m_colour);
	SlVec(g_SlVector4_Zero).Store(m_boundingSphere.m_sphere);

	SlAABB_CE box(SlVec(g_SlVector4_Zero), SlVec(kExtent.f));
	m_box.m_centre = box.m_centre;
	m_box.m_extent = box.m_extent;
	m_boundingSphere.Set(box);
	m_boundingSphere.Set(box);
}

SeLightManager::~SeLightManager()
{
}

// Not in the original: each display frame draws the lights that moved where they are at its time, as SeEntity.cpp does
// the entities. A frame sends the world blended and the light data as they are.
namespace
{
	SeInterpolation::Set g_SeLight_Interpolation;

	void SeLight_Send(void* key, const float* world, void*)
	{
		SeInstanceLightNode* const node = static_cast<SeInstanceLightNode*>(key);
		LightTaskData task;
		task.m_4 = 0;
		task.m_0 = 0;
		memcpy(task.m_world, world, sizeof(task.m_world));
		task.m_data = *static_cast<SeLightData*>(node);
		SlRenderer::AddRenderTask(node, &SeInstanceLightNode::OnUpdateForSceneManagerTask, &task, sizeof(task));
		++SeTickRate::g_statBlendSends;
	}
}

// any graph node: a no-op unless it is a light that moved (SeWindowManager_SnapTree: a respot or a model swap)
void SeLight_SnapInterpolationKey(void* key)
{
	g_SeLight_Interpolation.Snap(key, SeTickRate::g_simTick);
}

void SeLight_InterpolateRenderFrame(unsigned int tick, float alpha)
{
	g_SeLight_Interpolation.Emit(tick, alpha, &SeLight_Send, 0);
}

void SeInstanceLightNode::OnRemovedFromGraph()
{
	g_SeLight_Interpolation.Remove(this);
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InGraph) != 0)
	{
		ClearGraphFlags(1);
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::OnRemoveFromSceneManagerTask, 0, 0);
	}
}

void SeInstanceLightNode::OnDelete()
{
	SeInstanceNode::OnDelete();
	if (m_sceneLight.Get() != 0)
	{
		m_sceneLight = SlSceneRef<SlSceneLight>();
	}
	if (m_library.Get() != 0)
	{
		m_library = SlResPtr<SlLight>();
	}
}

void SeInstanceLightNode::UpdateLightDataInner(SlRenderContext& context, const SeLightData* data)
{
	switch (m_lightFlags & kLightFlag_TypeMask)
	{
	case kLightType_Spot:
		SlResPtr<SlLight>(m_library)->m_params.X() = data->m_range;
		{
			SlResPtr<SlLight> light(m_library);
			light->m_params.Y() = data->m_falloff - light->m_params.X();
			SlLight_UpdateSpotCone(&light);
		}
		SlResPtr<SlLight>(m_library)->m_params.Z() = data->m_attenuation;
		{
			SlResPtr<SlLight> light(m_library);
			light->m_coneAngle = static_cast<float>(data->m_innerAngle * kDegreesToRadians);
			light->m_params2.Y() = 1.0f / ((cos(static_cast<float>(light->m_coneAngle * 0.5f))) - light->m_params2.X());
		}
		{
			SlResPtr<SlLight> light(m_library);
			SlLight_SetSpotAngle(context, &light, static_cast<float>(data->m_outerAngle * g_DEBUG_LightScale2 * kDegreesToRadians));
		}
		break;
	case kLightType_Point:
		SlResPtr<SlLight>(m_library)->m_params.X() = data->m_range;
		{
			SlResPtr<SlLight> light(m_library);
			SlLight_SetRange(context, &light, data->m_falloff * g_DEBUG_LightScale);
		}
		SlResPtr<SlLight>(m_library)->m_params.Z() = data->m_attenuation;
		break;
	}
	SlSimdMath::SlVec(data->m_colour[0] * data->m_intensity, data->m_colour[1] * data->m_intensity,
		data->m_colour[2] * data->m_intensity, data->m_colour[3])
		.Store(m_library->m_colour);
}

void SlSceneLight::SetLight(const SlResPtr<SlLight>* reference)
{
	const SlResPtr<SlLight>& light = *reference;
	m_light = light;
	if (light.Get() != 0)
	{
		m_boundingSphere = light->m_boundingSphere.m_sphere;
		UpdateCullSphere();
	}
}

SlResPtr<SlLight> SlLight_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlLight), 16);
	return SlResPtr<SlLight>(new (memory) SlLight());
}

// Making the instance node (SeCreateNode<SeInstanceLightNode>): the constructor clears the scene light,
// the library light and the light group; the definition (no RTTI; laid out like the other transform
// definitions, with one more) makes it under the given name or under its own (with its timestamp) and
// fills it in.
SePtr<SeInstanceNode> SeDefinitionLightNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceTransformNode> instance;
	if (name == 0)
	{
		instance = SeCreateNode<SeInstanceLightNode>(this, GetName(), m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceLightNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}

SlResPtr<SlLight> SlLight_CreateAmbient()
{
	SlResPtr<SlLight> light = SlLight_Create();
	light->m_type = SlLightType_Ambient;
	return light;
}

SlResPtr<SlLight> SlLight_CreateDirectional()
{
	SlResPtr<SlLight> light = SlLight_Create();
	light->m_type = SlLightType_Directional;
	SlSimdMath::SlVec(kDirectionalParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kDirectionalParams2.f).Store(light->m_params2);
	return light;
}

SlResPtr<SlLight> SlLight_CreatePoint()
{
	SlResPtr<SlLight> light = SlLight_Create();
	light->m_type = SlLightType_Point;
	SlSimdMath::SlVec(kPointParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kPointParams2.f).Store(light->m_params2);
	return light;
}

SlResPtr<SlLight> SlLight_CreateSpot()
{
	SlResPtr<SlLight> light = SlLight_Create();
	light->m_type = SlLightType_Spot;
	SlSimdMath::SlVec(kSpotParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kSpotParams2.f).Store(light->m_params2);
	return light;
}

// Render thread, the queued add (OnAddedToGraph) and update (OnUpdatedWorldMatrix) of a light. The task data
// is 0x80 bytes: the node's world matrix and a copy of its SeLightData. When the light's type differs from the
// one its library light was made for (or there is none yet) the scene light drops its library light, a new
// one of the type is made and given to the scene light, and the scene light takes the "cast shadows" bit;
// then the light is updated and, unless it is already added or has no type, it is added to the main window's
// ambient / directional lights (at most 64) or to the scene manager.
void SeInstanceLightNode::OnAddToSceneManagerTask(SlRenderContext& context, void* parameters)
{
	const LightTaskData* const task = static_cast<const LightTaskData*>(parameters);
	if (((m_libraryType ^ task->m_data.m_lightFlags) & kLightFlag_TypeMask) != 0 || m_library.Get() == 0)
	{
		m_sceneLight->SetLight(&SlResPtr<SlLight>());
		switch (task->m_data.m_lightFlags & kLightFlag_TypeMask)
		{
		case kLightType_Ambient:
			m_library = SlResPtr<SlLight>(SlLight_CreateAmbient().Get());
			break;
		case kLightType_Directional:
			m_library = SlResPtr<SlLight>(SlLight_CreateDirectional().Get());
			break;
		case kLightType_Point:
			m_library = SlResPtr<SlLight>(SlLight_CreatePoint().Get());
			break;
		case kLightType_Spot:
			m_library = SlResPtr<SlLight>(SlLight_CreateSpot().Get());
			break;
		}
		m_sceneLight->SetLight(&SlResPtr<SlLight>(m_library));
		m_sceneLight->m_castShadows = (m_lightFlags & kLightFlag_CastShadows) != 0;
		m_libraryType ^= (m_libraryType ^ task->m_data.m_lightFlags) & kLightFlag_TypeMask;  // the light data's type bits (bit-field)
	}
	OnUpdateForSceneManagerTask(context, parameters);
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		const unsigned int type = m_lightFlags & kLightFlag_TypeMask;
		if (type != kLightType_None)
		{
			if (type == kLightType_Directional || type == kLightType_Ambient)
			{
				SeLightManager* const manager = SeLightManager::ms_pSE_RTTI_SINGLETON;
				const unsigned int count = manager->m_lightCount;
				if (count < 64)
				{
					manager->m_lightCount = count + 1;
					manager->m_lights[count] = this;
				}
			}
			else
			{
				SeWindowManager::ms_pSceneManager->AddLight(SlSceneRef<SlSceneLight>(m_sceneLight));
			}
			SetGraphFlags(SeInstanceNode::kGraphFlag_InScene);
		}
	}
}

// a changed type remakes the library light; then the light data goes to the library light, its
// bounding sphere and the world matrix to the scene light, each followed by the
// scene object's bounds update
void SeInstanceLightNode::OnUpdateForSceneManagerTask(SlRenderContext& context, void* parameters)
{
	const LightTaskData* const task = static_cast<const LightTaskData*>(parameters);
	if (((m_libraryType ^ task->m_data.m_lightFlags) & kLightFlag_TypeMask) != 0 || m_library.Get() == 0)
	{
		OnRemoveFromSceneManagerTask(context, parameters);
		OnAddToSceneManagerTask(context, parameters);
	}
	UpdateLightDataInner(context, &task->m_data);
	SlSceneLight* const scene = m_sceneLight.Get();
	scene->m_boundingSphere = m_library->m_boundingSphere.m_sphere;
	scene->UpdateCullSphere();
	SlSceneLight* const world = m_sceneLight.Get();
	SlSimdMath::SlVec(&task->m_world[0]).Store(world->m_matrix.row[0]);
	SlSimdMath::SlVec(&task->m_world[4]).Store(world->m_matrix.row[1]);
	SlSimdMath::SlVec(&task->m_world[8]).Store(world->m_matrix.row[2]);
	SlSimdMath::SlVec(&task->m_world[12]).Store(world->m_matrix.row[3]);
	world->UpdateCullSphere();
}

// Added to the graph: a light without light groups (bits 15 .. 26 of the light data) takes the default ones
// (0x1F8000), and the render thread is asked to add it (OnAddToSceneManagerTask) with a copy of the world matrix and the
// light data. A moved light that casts shadows moves the shadow camera; an added (or queued) one queues an
// update (OnUpdateForSceneManagerTask).
void SeInstanceLightNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InGraph) == 0)
	{
		if ((m_lightFlags & (kLightFlag_LayerLowMask | kLightFlag_LayerHighMask)) == 0)
		{
			m_lightFlags = (m_lightFlags & ~kLightFlag_LayerHighMask) | kLightFlag_LayerLowMask;
		}
		LightTaskData task;
		task.m_4 = 0;
		task.m_0 = 0;
		SlSimdMath::SlVec(m_world.row[0]).Store(&task.m_world[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(&task.m_world[4]);
		SlSimdMath::SlVec(m_world.row[2]).Store(&task.m_world[8]);
		SlSimdMath::SlVec(m_world.row[3]).Store(&task.m_world[12]);
		task.m_data = *static_cast<SeLightData*>(this);
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::OnAddToSceneManagerTask, &task, sizeof(task));
		SetGraphFlags(SeInstanceNode::kGraphFlag_InGraph);
	}
}

void SeInstanceLightNode::OnUpdatedWorldMatrix()
{
	if ((m_lightFlags & kLightFlag_CastShadows) != 0)
	{
		SlSimdMath::SlVec(m_world.row[0]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[1]);
		SlSimdMath::SlVec(m_world.row[2]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[2]);
		SlSimdMath::SlVec(m_world.row[3]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[3]);
		SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrixDirty = 1;
	}
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InGraph) != 0)
	{
		if (SeTickRate::g_tickLoop != 0 && (m_lightFlags & 0x80) == 0)
		{
			// (not in the original: the display frames send it)
			g_SeLight_Interpolation.Record(this, &m_world.row[0].X(), SeTickRate::g_simTick, 1);
			return;
		}
		LightTaskData task;
		task.m_4 = 0;
		task.m_0 = 0;
		SlSimdMath::SlVec(m_world.row[0]).Store(&task.m_world[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(&task.m_world[4]);
		SlSimdMath::SlVec(m_world.row[2]).Store(&task.m_world[8]);
		SlSimdMath::SlVec(m_world.row[3]).Store(&task.m_world[12]);
		task.m_data = *static_cast<SeLightData*>(this);
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::OnUpdateForSceneManagerTask, &task, sizeof(task));
	}
}

// not in the original
void SeLight_AddGlow(SeInstanceTransformNode& thing, const SlSimdMath::SlVector4& place, float reach, const SlColourf<0, 1, 2, 3>& colour)
{
	if (SlRayTracedLighting::s_shadows != 3 && SlRayTracedLighting::s_bounced == 0)
	{
		return;
	}
	const SePtr<SeInstanceLightNode> light(SeCreateNode<SeInstanceLightNode>(0, "Glow"));
	light->m_lightFlags = kLightFlag_LayerLowMask | kLightType_Point;
	light->m_colour = colour;
	light->m_falloff = reach;
	light->m_attenuation = 2.0f;
	light->SignalDirty();
	// (not with the thing's size, which would cut it off before it has faded)
	const SlSimdMath::SlVector4& side = thing.GetWorldMatrix()->row[0];
	const float size = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
	light->m_local = sSlMatrix4Identity;
	light->m_local.row[0].X() = light->m_local.row[1].Y() = light->m_local.row[2].Z() = size > 0.001f ? 1.0f / size : 1.0f;
	light->m_local.row[3] = place;
	light->LocalMatrixChanged();
	light->m_world = *thing.GetWorldMatrix();
	thing.AddChildTail(SePtr<SeGraphNode>(light.Get()));
}

// 0x0044C030 folded on PC with NavPathNodeInstanceNode::OnScheduledForDeletion
int SeInstanceLightNode::OnScheduledForDeletion()
{
	g_SeLight_Interpolation.Remove(this);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

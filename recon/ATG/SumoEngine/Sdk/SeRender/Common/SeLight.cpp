#include "SeCore/Common/SeRTTI.h"

#include "SeLightData.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include <new>
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlSceneManager/Common/SlSceneManager.h"

#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlLight.h"
#include "SeRender/Common/SeShadow.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeLight.h"

#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include <math.h>
#include "SeCore/Common/SeManagerBase.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlMathsConstants.h"

SlSceneRef<SlSceneLight > SlSceneLight_Create();                       // 0x00548F40

SeLightManager* SeLightManager::ms_pSE_RTTI_SINGLETON;                                  // 0x00E9A380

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

	// the default parameters (16-byte constants in the PC build)
	static const SlSimdConst::Vec4 kDirectionalParams = { { 1.0f, 1.0f, 1.0f, 1.0f } };
	static const SlSimdConst::Vec4 kDirectionalParams2 = { { -1.0f, 1.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kPointParams = { { 1.0f, 10.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kPointParams2 = { { -2.0f, 1.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kSpotParams = { { 1.0f, 10.0f, 1.0f, 0.0f } };
	static const SlSimdConst::Vec4 kSpotParams2 = { { 0.0f, 0.4f, 1.0f, 0.0f } };
}

// The library lights (SlLight, 0x80 bytes from the render allocator, counted): one per light type (1 ambient,
// 2 directional, 3 point, 4 spot) with its default parameters (four floats each).

SlResPtr<SlLight > SlLight_Create();                                   // 0x00549D90
SlResPtr<SlLight > SlLight_CreateAmbient();                            // 0x00549EF0
SlResPtr<SlLight > SlLight_CreateDirectional();                        // 0x00549F20
SlResPtr<SlLight > SlLight_CreatePoint();                              // 0x00549F60
SlResPtr<SlLight > SlLight_CreateSpot();                               // 0x00549FA0

void SlLight_SetRange(SlRenderContext& context, SlResPtr<SlLight >* light, float range);       // 0x00548BA0
void SlLight_UpdateSpotCone(SlResPtr<SlLight >* light);                                         // 0x00548C40
void SlLight_SetSpotAngle(SlRenderContext& context, SlResPtr<SlLight >* light, float angle);   // 0x00548ED0

float g_fSeLightRangeScale = 1.0f;                                    // 0x00B063D4 (1.0)
float g_fSeLightSpotAngleScale = 1.0f;                                // 0x00B063D8 (1.0)

// Render thread, the queued add (OnAddedToGraph) and update (OnUpdatedWorldMatrix) of a light. The task data
// is 0x80 bytes: the node's world matrix and a copy of its SeLightData. When the light's type differs from the
// one its library light was made for (or there is none yet) the scene light drops its library light, a new
// one of the type is made and given to the scene light, and the scene light takes the "cast shadows" bit;
// then the light is updated and, unless it is already added or has no type, it is added to the main window's
// ambient / directional lights (at most 64) or to the scene manager.
// the argument block of the add and update tasks
struct LightTaskData
{
	unsigned int m_0;
	unsigned int m_4;
	unsigned int m_8;
	unsigned int m_C;
	float m_world[16];                                  // +0x10, 16-aligned
	SeLightData m_data;                               // +0x50
};

// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.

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

SlSceneRef<SlSceneObject > SeInstanceLightNode::GetSlSceneObject()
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
	m_lightFlags = 0x1F8000;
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

// The definition light's destructor has nothing of its own to do (the deleting destructor
// 0x00548B60 stores the vtable and runs the transform definition's).

SeDefinitionLightNode::~SeDefinitionLightNode()
{
}
// The point light's sphere round its own origin, the box that holds it and the falloff that is
// left of the range past the light's start.
void SlLight_SetRange(SlRenderContext& context, SlResPtr<SlLight >* light, float range)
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

void SlLight_UpdateSpotCone(SlResPtr<SlLight >* light)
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

// The light manager's end: only its light pointers go.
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
void SeInstanceLightNode::RemoveFromSceneTask(SlRenderContext& context, void*)
{
	if ((m_graphFlags & 2) == 0 || (m_libraryType & 7) == kLightType_None)
	{
		return;
	}
	const unsigned int type = m_lightFlags & 7;
	if (type == kLightType_Directional || type == kLightType_Ambient)
	{
		SeLightManager::ms_pSE_RTTI_SINGLETON->RemoveLight(context, this);
	}
	else
	{
		const SlSceneRef<SlSceneLight > light(m_sceneLight);
		SeWindowManager::ms_pSceneManager->RemoveLight(light);
	}
	m_graphFlags &= ~2u;
}

// the outer cone's cosine and the reciprocal of the span to the inner one's
void SlLight_SetSpotAngle(SlRenderContext& context, SlResPtr<SlLight >* light, float angle)
{
	light->Get()->m_spotAngle = angle;
	SlLight* const self = light->Get();
	self->m_params2.X() = cos(self->m_spotAngle * 0.5f);
	self->m_params2.Y() = 1.0f / (cos(self->m_coneAngle * 0.5f) - self->m_params2.X());
	SlLight_UpdateSpotCone(light);
}

SlSceneRef<SlSceneLight > SlSceneLight_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(0xE0, 0x10);
	return SlSceneRef<SlSceneLight >(new (memory) SlSceneLight());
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
	m_sceneLight = SlSceneRef<SlSceneLight >(SlSceneLight_Create().Get());
	m_sceneLight->SetLayerMask(0);
	m_sceneLight->SetWindowMask(0x20FFF000);
	m_sceneLight->SetDrawFlags(0x3F000);
	m_sceneLight->m_passFlags = 8;
	m_sceneLight->m_cell = m_group;
	return 1;
}

// The window about to draw hands the scene manager the switched on lights: up to eight of the first type and eight
// of the second.
void SeLightManager::SetSceneLights(SlRenderContext& context, void*)
{
	SlSceneRef<SlSceneLight > firstType[8];
	SlSceneRef<SlSceneLight > secondType[8];
	unsigned int firstCount = 0;
	unsigned int secondCount = 0;
	for (unsigned int i = 0; i < m_lightCount; ++i)
	{
		SeInstanceLightNode* const light = m_lights[i].Get();
		if ((light->m_nodeFlags & SeNodeBaseFlag_RenderActive) == 0)
		{
			continue;
		}
		const unsigned int type = light->m_lightFlags & 7;
		if (type == kLightType_Ambient)
		{
			if (firstCount < 8)
			{
				firstType[firstCount] = SlSceneRef<SlSceneLight >(light->m_sceneLight);
				++firstCount;
			}
			// (when full) The empty function called here is left out; its name is unknown.
		}
		else if (type == kLightType_Directional)
		{
			if (secondCount < 8)
			{
				secondType[secondCount] = SlSceneRef<SlSceneLight >(light->m_sceneLight);
				++secondCount;
			}
			// (when full) The empty function called here is left out; its name is unknown.
		}
	}
	SeWindowManager::ms_pSceneManager->SetLights(&context, firstCount, firstType, secondCount, secondType);
}

// A new library light: no type, a black colour, and bounds that hold everything (a box of ten
// million each way round the origin, the sphere that holds it).
SlLight::SlLight()
{
	using namespace SlSimdMath;
	static const SlSimdConst::Vec4 kExtent = { { 10000000.0f, 10000000.0f, 10000000.0f, 0.0f } };
	m_type = SlLightType_None;
	SlVec(SlSimdMath::cWAxis).Store(m_colour);
	SlVec(SlSimdMath::cWAxis).Store(m_box.m_centre);
	SlVec(SlSimdMath::cZero).Store(m_box.m_extent);
	SlVec(g_SlVector4_Zero).Store(m_boundingSphere.m_sphere);

	SlAABB_CE box;
	box.Set(SlVec(g_SlVector4_Zero), SlVec(kExtent.f));
	m_box.m_centre = box.m_centre;
	m_box.m_extent = box.m_extent;
	m_boundingSphere.Set(box);
	m_boundingSphere.Set(box);
}

SeLightManager::~SeLightManager()
{
}

void SeInstanceLightNode::OnRemovedFromGraph()
{
	const unsigned int flags = m_graphFlags;
	if ((flags & 1) != 0)
	{
		m_graphFlags = flags & ~1u;
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::RemoveFromSceneTask, 0, 0);
	}
}

void SeInstanceLightNode::OnDelete()
{
	SeInstanceNode::OnDelete();
	if (m_sceneLight.Get() != 0)
	{
		m_sceneLight = SlSceneRef<SlSceneLight >();
	}
	if (m_library.Get() != 0)
	{
		m_library = SlResPtr<SlLight >();
	}
}

void SeInstanceLightNode::SetLightParams(SlRenderContext& context, const SeLightData* data)
{
	switch (m_lightFlags & 7)
	{
	case kLightType_Spot:
		SlResPtr<SlLight >(m_library)->m_params.X() = data->m_range;
		{
			SlResPtr<SlLight > light(m_library);
			light->m_params.Y() = data->m_falloff - light->m_params.X();
			SlLight_UpdateSpotCone(&light);
		}
		SlResPtr<SlLight >(m_library)->m_params.Z() = data->m_attenuation;
		{
			SlResPtr<SlLight > light(m_library);
			light->m_coneAngle = static_cast<float>(data->m_innerAngle * kDegreesToRadians);
			light->m_params2.Y() = 1.0f / ((cos(static_cast<float>(light->m_coneAngle * 0.5f))) - light->m_params2.X());
		}
		{
			SlResPtr<SlLight > light(m_library);
			SlLight_SetSpotAngle(context, &light, static_cast<float>(data->m_outerAngle * g_fSeLightSpotAngleScale * kDegreesToRadians));
		}
		break;
	case kLightType_Point:
		SlResPtr<SlLight >(m_library)->m_params.X() = data->m_range;
		{
			SlResPtr<SlLight > light(m_library);
			SlLight_SetRange(context, &light, data->m_falloff * g_fSeLightRangeScale);
		}
		SlResPtr<SlLight >(m_library)->m_params.Z() = data->m_attenuation;
		break;
	}
	SlSimdMath::SlVec(data->m_colour[0] * data->m_intensity, data->m_colour[1] * data->m_intensity,
		data->m_colour[2] * data->m_intensity, data->m_colour[3])
		.Store(m_library->m_colour);
}

void SlSceneLight::SetLight(const SlResPtr<SlLight >* reference)
{
	const SlResPtr<SlLight >& light = *reference;
	m_light = light;
	if (light.Get() != 0)
	{
		m_boundingSphere = light->m_boundingSphere.m_sphere;
		UpdateCullSphere();
	}
}

SlResPtr<SlLight > SlLight_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlLight), 0x10);
	return SlResPtr<SlLight >(new (memory) SlLight());
}

// Making the instance node (SeCreateNode<SeInstanceLightNode>): the constructor clears the scene light,
// the library light and the light group; the definition (no RTTI; laid out like the other transform
// definitions, with one more) makes it under the given name or under its own (with its timestamp) and
// fills it in.

SePtr<SeInstanceNode > SeDefinitionLightNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceTransformNode > instance;
	if (name == 0)
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceLightNode>(this, ownName, m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceLightNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode >(instance.Get());
}

SlResPtr<SlLight > SlLight_CreateAmbient()
{
	SlResPtr<SlLight > light = SlLight_Create();
	light->m_type = SlLightType_Ambient;
	return light;
}

SlResPtr<SlLight > SlLight_CreateDirectional()
{
	SlResPtr<SlLight > light = SlLight_Create();
	light->m_type = SlLightType_Directional;
	SlSimdMath::SlVec(kDirectionalParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kDirectionalParams2.f).Store(light->m_params2);
	return light;
}

SlResPtr<SlLight > SlLight_CreatePoint()
{
	SlResPtr<SlLight > light = SlLight_Create();
	light->m_type = SlLightType_Point;
	SlSimdMath::SlVec(kPointParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kPointParams2.f).Store(light->m_params2);
	return light;
}

SlResPtr<SlLight > SlLight_CreateSpot()
{
	SlResPtr<SlLight > light = SlLight_Create();
	light->m_type = SlLightType_Spot;
	SlSimdMath::SlVec(kSpotParams.f).Store(light->m_params);
	SlSimdMath::SlVec(kSpotParams2.f).Store(light->m_params2);
	return light;
}

void SeInstanceLightNode::AddToSceneTask(SlRenderContext& context, void* parameters)
{
	const LightTaskData* const task = static_cast<const LightTaskData*>(parameters);
	if (((m_libraryType ^ task->m_data.m_lightFlags) & 7) != 0 || m_library.Get() == 0)
	{
		m_sceneLight->SetLight(&SlResPtr<SlLight >());
		SlResPtr<SlLight >& library = m_library;
		switch (task->m_data.m_lightFlags & 7)
		{
		case kLightType_Ambient:
			library = SlResPtr<SlLight >(SlLight_CreateAmbient().Get());
			break;
		case kLightType_Directional:
			library = SlResPtr<SlLight >(SlLight_CreateDirectional().Get());
			break;
		case kLightType_Point:
			library = SlResPtr<SlLight >(SlLight_CreatePoint().Get());
			break;
		case kLightType_Spot:
			library = SlResPtr<SlLight >(SlLight_CreateSpot().Get());
			break;
		}
		m_sceneLight->SetLight(&SlResPtr<SlLight >(library));
		m_sceneLight->m_castShadows = (m_lightFlags & 0x80) != 0;
		m_libraryType ^= (m_libraryType ^ task->m_data.m_lightFlags) & 7;  // the light data's type bits (bit-field)
	}
	UpdateTask(context, parameters);
	if ((m_graphFlags & 2) == 0)
	{
		const unsigned int type = m_lightFlags & 7;
		if (type != kLightType_None)
		{
			if (type == kLightType_Directional || type == kLightType_Ambient)
			{
				SeLightManager* const manager = SeLightManager::ms_pSE_RTTI_SINGLETON;
				const unsigned int count = manager->m_lightCount;
				if (count < 0x40)
				{
					manager->m_lightCount = count + 1;
					manager->m_lights[count] = this;
				}
			}
			else
			{
				SeWindowManager::ms_pSceneManager->AddLight(SlSceneRef<SlSceneLight >(m_sceneLight));
			}
			m_graphFlags |= 2;
		}
	}
}

// a changed type remakes the library light; then the light data goes to the library light, its
// bounding sphere and the world matrix to the scene light, each followed by the
// scene object's bounds update
void SeInstanceLightNode::UpdateTask(SlRenderContext& context, void* parameters)
{
	const LightTaskData* const task = static_cast<const LightTaskData*>(parameters);
	if (((m_libraryType ^ task->m_data.m_lightFlags) & 7) != 0 || m_library.Get() == 0)
	{
		RemoveFromSceneTask(context, parameters);
		AddToSceneTask(context, parameters);
	}
	SetLightParams(context, &task->m_data);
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
// (0x3F000), and the render thread is asked to add it (AddToSceneTask) with a copy of the world matrix and the
// light data. A moved light that casts shadows moves the shadow camera; an added (or queued) one queues an
// update (UpdateTask).

void SeInstanceLightNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	if ((m_graphFlags & 1) == 0)
	{
		if ((m_lightFlags & 0x7FF8000) == 0)
		{
			m_lightFlags = (m_lightFlags & ~0x7E00000u) | 0x1F8000;
		}
		LightTaskData task;
		task.m_4 = 0;
		task.m_0 = 0;
		SlSimdMath::SlVec(m_world.row[0]).Store(&task.m_world[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(&task.m_world[4]);
		SlSimdMath::SlVec(m_world.row[2]).Store(&task.m_world[8]);
		SlSimdMath::SlVec(m_world.row[3]).Store(&task.m_world[12]);
		task.m_data = *static_cast<SeLightData*>(this);
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::AddToSceneTask, &task, sizeof(task));
		m_graphFlags |= 1;
	}
}

void SeInstanceLightNode::OnUpdatedWorldMatrix()
{
	if ((m_lightFlags & 0x80) != 0)
	{
		SlSimdMath::SlVec(m_world.row[0]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[1]);
		SlSimdMath::SlVec(m_world.row[2]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[2]);
		SlSimdMath::SlVec(m_world.row[3]).Store(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix.row[3]);
		SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrixDirty = 1;
	}
	if ((m_graphFlags & 1) != 0)
	{
		LightTaskData task;
		task.m_4 = 0;
		task.m_0 = 0;
		SlSimdMath::SlVec(m_world.row[0]).Store(&task.m_world[0]);
		SlSimdMath::SlVec(m_world.row[1]).Store(&task.m_world[4]);
		SlSimdMath::SlVec(m_world.row[2]).Store(&task.m_world[8]);
		SlSimdMath::SlVec(m_world.row[3]).Store(&task.m_world[12]);
		task.m_data = *static_cast<SeLightData*>(this);
		SlRenderer::AddRenderTask(this, &SeInstanceLightNode::UpdateTask, &task, sizeof(task));
	}
}

// 0x0044C030 folded on PC with NavPathNodeInstanceNode::OnScheduledForDeletion
int SeInstanceLightNode::OnScheduledForDeletion()
{
	return this->::SeInstanceTransformNode::OnScheduledForDeletion();
}

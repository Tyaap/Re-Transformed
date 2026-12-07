#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlLight.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include <string.h>
#include "SlSceneTaskList.h"
#include "SlSceneThreading.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlVertexElement.h"
#include <new>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlAnimation/Common/SlEngineInitParams.h"

// The manager's render task: the vertex declaration (position, one set of texture coordinates) and the
// default materials.
// The sphere tree, the sort list and the entity table; the render thread does the rest.
namespace
{
	const unsigned int kMaxUnlit = 0x10;
}

int g_SlScene_GiState;                                               // 0x00BC6994

SlAllocator::HeapAllocator g_SlScene_TempAllocator;                // 0x00BC6988

// The scene manager's defaults: room for 0x2000 entities, a 0x1000 sort list.
SlSceneManagerSettings::SlSceneManagerSettings()
{
	m_maxEntities = 0x2000;
	m_sortListSize = 0x1000;
}

int SlScene_GetGiState()
{
	return g_SlScene_GiState;
}

// The count of the windows' scene renders: a window's render task counts itself before it
// processes its task list.
void SlSceneManager::CountRender(SlRenderContext&, void*)
{
	++m_renderCount;
}

// an entity gets a sphere in the manager's sphere tree and the manager keeps a reference to it
void SlSceneManager::AddEntity(const SlSceneRef<SlSceneEntity >& entity)
{
	SlSceneEntity* const object = entity.Get();
	object->m_pCullSphere = m_pSphereTreeFactory->AddSphere(object->m_cullSphere, object);
	SlSceneRef<SlSceneEntity >::AddRef(entity.Get());  // read again (0x0062A43B)
}

// an unlit entity kept (while there is room for it)
void SlSceneManager::AddUnlitEntity(const SlSceneRef<SlSceneEntity >& entity)
{
	if (m_unlitCount < kMaxUnlit)
	{
		m_unlitEntities[m_unlitCount] = entity.Get();
		SlSceneRef<SlSceneEntity >::AddRef(m_unlitEntities[m_unlitCount]);
		++m_unlitCount;
	}
}

// The entities on all the asked-for layers and any of the pass's flags, gathered into a sort
// list (the manager's own when none is given; its high-water mark kept).
void SlSceneManager::GatherRenderables(SlRenderContext& context, unsigned int layers, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if (list == 0)
	{
		list = m_pSortList;
	}
	if (list->m_highWater <= list->m_count)
	{
		list->m_highWater = list->m_count;
	}
	list->m_count = 0;
	list->m_overflow = 0;
	for (unsigned int i = 0; i < m_entityCount; ++i)
	{
		SlSceneEntity* const entity = m_pEntities[i];
		if (layers != 0 && (entity->m_layerMask & layers) == layers && (entity->m_passFlags & flags) != 0)
		{
			entity->GatherRenderables(context, flags, pass, list);
		}
	}
}

// an entity's sphere taken out of the sphere tree and the manager's reference dropped
void SlSceneManager::RemoveEntity(const SlSceneRef<SlSceneEntity >& entity)
{
	SlSceneEntity* const object = entity.Get();
	if (object->m_pCullSphere != 0)
	{
		m_pSphereTreeFactory->Remove(object->m_pCullSphere);
	}
	object->m_pCullSphere = 0;
	SlSceneRef<SlSceneEntity >::Release(entity.Get());
}

// every keeping of an unlit entity dropped, the rest moved down
void SlSceneManager::RemoveUnlitEntity(const SlSceneRef<SlSceneEntity >& entity)
{
	unsigned int i = 0;
	while (i < m_unlitCount)
	{
		SlSceneEntity** const slot = &m_unlitEntities[i];
		if (*slot != entity.Get())
		{
			++i;
			continue;
		}
		SlSceneRef<SlSceneEntity >::Release(*slot);
		const unsigned int after = m_unlitCount - i - 1;
		if (after != 0)
		{
			memmove(slot, slot + 1, after * 4);
		}
		--m_unlitCount;
	}
}

// the frame's task list run over this scene, after the threading hooks start the frame
void SlSceneManager::Process(SlRenderContext& context, void* tasks)
{
	SlSceneThreading::GetInstance().StartFrame(context);
	static_cast<SlSceneTaskList*>(tasks)->Process(context, this);
}

// The window hands over its lights for the frame (the first argument is not used): both arrays are
// copied whole, each with its count.
void SlSceneManager::SetLights(void*, unsigned int type1Count, const SlSceneRef<SlSceneLight >* type1Lights, unsigned int count, const SlSceneRef<SlSceneLight >* lights)
{
	for (int i = 0; i < 8; ++i)
	{
		m_type1Lights[i] = type1Lights[i];
		m_lights[i] = lights[i];
	}
	m_type1LightCount = type1Count;
	m_lightCount = count;
}

// On the render thread: what Init made goes (the threading hooks shut down in between).
void SlSceneManager::Shutdown(SlRenderContext& context, void*)
{
	m_vertexDeclaration = SlResPtr<SlVertexDeclaration>();
	SlSceneThreading::GetInstance().Shutdown(context);
	m_platform.KillShaders(context);
}

void SlSceneManager::Shutdown()
{
	SlRenderer::AddRenderTask(this, &SlSceneManager::Shutdown, 0, 0);
	SlRenderer::FlushQueue(1);
}

void SlSceneManager::Init(const SlSceneManagerSettings& settings)
{
	void* memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneSphereTreeFactory), 0x10);
	m_pSphereTreeFactory = new (memory) SlSceneSphereTreeFactory();
	m_pSphereTreeFactory->Init(settings.m_maxEntities);
	memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSceneSortList), 0x10);
	m_pSortList = new (memory) SlSceneSortList();
	m_pSortList->Init(settings.m_sortListSize);
	m_pEntities = static_cast<SlSceneEntity**>(g_SlSceneAllocator.m_pAllocLow(settings.m_maxEntities * sizeof(SlSceneEntity*), 0x10));
	m_entityCapacity = settings.m_maxEntities;
	SlRenderer::AddRenderTask(this, &SlSceneManager::Init, 0, 0);
}

// a light of the first two library types goes on its list; any other gets a sphere in the sphere
// tree, and the manager keeps a reference to it
void SlSceneManager::AddLight(const SlSceneRef<SlSceneLight >& light)
{
	SlSceneLight* const object = light.Get();
	const unsigned int type = object->m_light.Get()->m_type;
	if (type == 1)
	{
		const unsigned int count = m_type1LightCount;
		if (count < 8)
		{
			m_type1LightCount = count + 1;
			m_type1Lights[count] = light;
		}
	}
	else if (type == 2)
	{
		const unsigned int count = m_lightCount;
		if (count < 8)
		{
			m_lightCount = count + 1;
			m_lights[count] = light;
		}
	}
	else
	{
		object->m_pCullSphere = m_pSphereTreeFactory->AddSphere(object->m_cullSphere, object);
		SlSceneRef<SlSceneLight >::AddRef(light.Get());
	}
}

void SlSceneManager::Init(SlRenderContext& context, void*)
{
	m_vertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_vertexDeclaration->SetNumElements(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 0xC, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_vertexDeclaration->Create(context);
	m_platform.InitShaders(context);
	SlSceneThreading::GetInstance().Init(context);
}

// As AddLight put it: out of its list, the last of the list taking its place, or out of the sphere tree.

void SlSceneManager::RemoveLight(const SlSceneRef<SlSceneLight >& light)
{
	SlSceneLight* const object = light.Get();
	const unsigned int type = object->m_light.Get()->m_type;
	if (type == 1)
	{
		for (unsigned int i = 0; i < m_type1LightCount; ++i)
		{
			if (m_type1Lights[i].Get() == object)
			{
				m_type1Lights[i] = m_type1Lights[m_type1LightCount - 1];
				--m_type1LightCount;
				m_type1Lights[m_type1LightCount] = SlSceneRef<SlSceneLight >();
				break;
			}
		}
	}
	else if (type == 2)
	{
		for (unsigned int i = 0; i < m_lightCount; ++i)
		{
			if (m_lights[i].Get() == object)
			{
				m_lights[i] = m_lights[m_lightCount - 1];
				--m_lightCount;
				m_lights[m_lightCount] = SlSceneRef<SlSceneLight >();
				break;
			}
		}
	}
	else
	{
		if (object->m_pCullSphere != 0)
		{
			m_pSphereTreeFactory->Remove(object->m_pCullSphere);
		}
		object->m_pCullSphere = 0;
		SlSceneRef<SlSceneLight >::Release(object);
	}
}

// A new scene manager: the cull matrix is the identity, no sphere tree, sort list, entities or
// lights yet (Init makes them).
SlSceneManager::SlSceneManager()
	: m_cullMatrix(g_SlMatrix4_Identity),
	m_pSphereTreeFactory(0),
	m_renderCount(0),
	m_type1LightCount(0),
	m_lightCount(0),
	m_pEntities(0),
	m_entityCount(0),
	m_entityCapacity(0),
	m_unlitCount(0)
{
}

// The factory and the sort list are this manager's own; the references let go of themselves.
SlSceneManager::~SlSceneManager()
{
	SlSceneSphereTreeFactory* const factory = m_pSphereTreeFactory;
	if (factory != 0)
	{
		factory->~SlSceneSphereTreeFactory();
		g_SlSceneAllocator.m_pFree(factory);
	}
	SlSceneSortList* const list = m_pSortList;
	if (list != 0)
	{
		list->~SlSceneSortList();
		g_SlSceneAllocator.m_pFree(list);
	}
	if (m_pEntities != 0)
	{
		g_SlSceneAllocator.m_pFree(m_pEntities);
	}
}

bool SlSceneManager::SetCullMatrix(const SlSimdMath::SlMatrix4* matrix)
{
	if (matrix == 0)
	{
		SlSimdMath::SlMat::Identity().Store(m_cullMatrix);
		m_entityCount = 0;
		return 1;
	}
	// compared word by word, the difference kept (as SlScenePSSMTask::SetLightMatrix)
	const unsigned int* const cull = reinterpret_cast<const unsigned int*>(&m_cullMatrix);
	const unsigned int* const words = reinterpret_cast<const unsigned int*>(matrix);
	int diff = 0;
	for (unsigned int i = 0; i < 16 && diff == 0; ++i)
	{
		diff = cull[i] - words[i];
	}
	if (diff == 0)
	{
		return 0;
	}
	m_entityCount = 0;
	SlSimdMath::CopyMatrix(m_cullMatrix, *matrix);
	return 1;
}

SlEngineAllocatorParams::SlEngineAllocatorParams() : m_pSceneAllocator(0), m_pTempAllocator(0)
{
}

void SlRenderer_SetAllocators(const SlEngineAllocatorParams& params)
{
	const SlAllocator::HeapAllocator* const scene = params.m_pSceneAllocator;
	if (scene != 0)
	{
		g_SlSceneAllocator = *scene;
	}
	const SlAllocator::HeapAllocator* const temp = params.m_pTempAllocator;
	if (temp != 0)
	{
		g_SlScene_TempAllocator = *temp;
	}
}

#include "SlSceneManager/Common/SlScenePostTask.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "SlRender/Common/SlDisplay.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlRender/Common/SlMaterial2.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlStringT.h"
#include "SlSceneAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class SlSceneManager;

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's (inlined).

int SlScenePostTask::Id() const
{
	return SlScenePostTask::ClassId();
}

int SlScenePostTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlScenePostTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// Process: the post objects (the count and the array of them) draw into the task's target in its
// viewport (its size) with its render state after the target is cleared, under a pixel space
// orthographic projection (left-handed, y down) moved to
// the top left corner and the identity world and view; each object's draw function runs.
void SlScenePostTask::Process(SlRenderContext& context, SlSceneManager* scene)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	const float halfWidth = static_cast<float>(m_viewport.m_width) * 0.5f;
	const float halfHeight = static_cast<float>(m_viewport.m_height) * 0.5f;
	SlSimdMath::SlMatrixStack::PushMatrix();
	SlSimdMath::SlMatrixStack::OrthoLH(-halfWidth, halfWidth, halfHeight, -halfHeight, 0.0f, 1.0f);
	SlSimdMath::SlMatrix4 projection;
	SlSimdMath::SlMatrixStack::GetMatrix(&projection);
	SlSimdMath::SlMatrixStack::PopMatrix();
	SlSimdMath::SlMatrixStack::UnitMatrix();
	SlSimdMath::SlMatrixStack::Translate(-1.0f, 1.0f, 0.0f);
	SlSimdMath::SlMatrixStack::MultiMatrix(projection);
	SlSimdMath::SlMatrixStack::GetMatrix(&projection);
	SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
	SlModelLibrary::SetViewMatrix(context, g_SlMatrix4_Identity);
	SlModelLibrary::SetProjectionMatrix(context, projection);
	for (unsigned int i = 0; i < m_numObjects; ++i)
	{
		m_pObjects[i]->Process(context, scene);
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// releases every counted reference of the array and frees it
void SlSceneRefArray_Free(const SlAllocator::HeapAllocator* allocator, SlSceneRef<SlScenePostObject>* references, unsigned int count)
{
	if (references == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		references[i].~SlSceneRef();
	}
	allocator->m_pFree(references);
}

template class ::SlSceneRef<SlScenePostObject>;

SlScenePostTask::SlScenePostTask()
{
	m_numObjects = 0;
	m_pObjects = 0;
	SlStringT<char>::IntAssign(m_name, "Post", SlStringT<char>::IntGetLength("Post"));
}

SlSceneRef<SlScenePostTask> SlScenePostTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(0x110, 0x10);
	SlScenePostTask* const task = new (memory) SlScenePostTask();
	return SlSceneRef<SlScenePostTask>(task);
}

SlScenePostTask::~SlScenePostTask()
{
	SlSceneRefArray_Free(&g_SlSceneAllocator, m_pObjects, m_numObjects);
}

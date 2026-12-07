#include "SlSceneManager/Common/SlScenePostObject.h"
#include "SlSceneManager.h"
#include "SlSceneCamera.h"
#include <new>
#include "SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlSceneAllocator.h"

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's (inlined).

int SlScenePostObject::Id() const
{
	return SlScenePostObject::ClassId();
}

int SlScenePostObject::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlScenePostObject::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// a new post object (drawn, without a material yet) in a counted reference
SlSceneRef<SlScenePostObject> SlScenePostObject_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(0x18, 0x10);
	SlScenePostObject* const object = new (memory) SlScenePostObject();
	return SlSceneRef<SlScenePostObject>(object);
}

// the material dropped (vtable slot 0 is the deleting form)
SlScenePostObject::~SlScenePostObject()
{
}

// One quad over the current viewport in pixels with the post material (when drawn and there
// is a material).
void SlScenePostObject::Process(SlRenderContext& context, SlSceneManager* manager)
{
	if (m_enabled == 0 || SlResPtr<SlMaterial2>(m_material).Get() == 0)
	{
		return;
	}
	const SlViewport* const viewport = SlRenderer::GetCurrentViewport(context);
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_material = m_material;
	params.m_pass = m_pass;
	params.m_passArg = m_passArg;
	params.m_declaration = manager->m_vertexDeclaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	float* vertices = 0;
	unsigned short* indices = 0;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	// the full screen quad: x, y, z, u, v
	vertices[0] = 0.0f;
	vertices[1] = 0.0f;
	vertices[2] = 0.0f;
	vertices[3] = 0.0f;
	vertices[4] = 0.0f;
	vertices[5] = static_cast<float>(viewport->m_width);
	vertices[6] = 0.0f;
	vertices[7] = 0.0f;
	vertices[8] = 1.0f;
	vertices[9] = 0.0f;
	vertices[10] = 0.0f;
	vertices[11] = static_cast<float>(viewport->m_height);
	vertices[12] = 0.0f;
	vertices[13] = 0.0f;
	vertices[14] = 1.0f;
	vertices[15] = static_cast<float>(viewport->m_width);
	vertices[16] = static_cast<float>(viewport->m_height);
	vertices[17] = 0.0f;
	vertices[18] = 1.0f;
	vertices[19] = 1.0f;
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 1;
	indices[4] = 2;
	indices[5] = 3;
	platform->End(context);
}

#include "SlMemory/Common/SlMemory.h"
#include "SlMaterialBinding.h"
#include "SlVertexDeclaration.h"
#include "SlPrimitive.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlShader.h"
#include <windows.h>
// The count goes up in the platform constructor.
#include "SlInterlocked.h"
#include "SlResourceCounter.h"
#include "SlRender/Common/SlRenderAllocator.h"

namespace
{
	// The declaration is copied (Create counts it up and down around the call). The platform part of
	// the binding: nothing on the PC.
	void CreatePlatformBinding(SlResPtr<SlVertexDeclaration>)
	{
	}
}

void SlMaterialBinding::Create(SlRenderContext&, const SlResPtr<SlShader>& shader, SlResPtr<SlVertexDeclaration> declaration)
{
	m_shader = shader;
	m_declarationCount = 1;
	m_declarations[0] = declaration;
	CreatePlatformBinding(declaration);
}

SlResourceCounter g_SlMaterialBindingCounter("SlMaterialBinding");  // 0x00EBFFC4

SlMaterialBinding::~SlMaterialBinding()
{
	InterlockedDecrement(&g_SlMaterialBindingCounter.m_count);
}

void SlMaterialBindingPtr_Release(void** pointer)
{
	SlMaterialBinding* const binding = static_cast<SlMaterialBinding*>(*pointer);
	if (binding != 0 && InterlockedDecrement(&binding->m_refCount) == 0)
	{
		binding->~SlMaterialBinding();
		g_SlRenderAllocator.Free(binding);
	}
}

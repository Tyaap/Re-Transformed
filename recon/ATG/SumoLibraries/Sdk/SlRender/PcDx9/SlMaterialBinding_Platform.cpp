// A new binding (0x28 bytes): no shader, no references, no declarations (the
// count; four slots, emptied), itself as its platform part; the bindings count goes up.
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlMaterialBinding_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlResourceCounter.h"

SlMaterialBinding_Platform::SlMaterialBinding_Platform(SlMaterialBinding&)
{
	m_pSelf = this;
	InterlockedIncrement(&g_SlMaterialBindingCounter.m_count);
	for (int i = 0; i < 4; ++i)
	{
		m_declarations[i].Reset();
	}
}

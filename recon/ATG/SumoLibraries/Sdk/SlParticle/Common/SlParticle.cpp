// The particle library's frame: Init keeps the allocator functions it is given (alloc, aligned
// alloc, free), makes room for 512 systems to render (grown
// by 32), starts the platform part and the double buffer index; once, it also runs
// a one-time initialiser of its own (its flag first). StartUpdate empties the render list and starts
// the platform's frame with the updating flag set; EndFrame swaps the buffer index
// and clears the flag.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SlParticle.h"

#include "SlParticle_Platform.h"
#include "SlParticleInitParams.h"
#include <windows.h>

#include "SlParticleAllocator.h"
SlInterlockedS32 g_SlParticle_BufferIndex;                              // 0x00BC661C
SlAllocator::HeapAllocator g_SlParticleAllocator;                         // 0x00BC6620
SlParticleStaticInit g_SlParticle_StaticInit;                      // 0x00BC6AFC

void SlParticle::EndFrame()
{
	const LONG index = g_SlParticle_BufferIndex.Get();
	g_SlParticle_BufferIndex.Set(index ^ 1);
	ms_ParticleThreadsActive.Set(0);
}

void SlParticle::StartUpdate()
{
	g_SlParticle_RenderSystems.m_uCount = 0;
	SlParticle_Platform::StartUpdate();
	ms_ParticleThreadsActive.Set(1);
}

void SlParticle::Init(const SlParticleInitParams& params)
{
	g_SlParticleAllocator = *params.m_pAllocators;
	g_SlParticle_RenderSystems.Reserve(0x200);
	g_SlParticle_RenderSystems.m_uGrowBy = 0x20;
	SlParticle_Platform::Init(params);
	g_SlParticle_BufferIndex.Set(0);
	if (g_SlParticle_StaticInit.m_initialised == 0)
	{
		g_SlParticle_StaticInit.Init();
	}
}

// the library's one-time set-up
void SlParticleStaticInit::Init()
{
	if (m_initialised == 0)
	{
		m_initialised = 1;
	}
}

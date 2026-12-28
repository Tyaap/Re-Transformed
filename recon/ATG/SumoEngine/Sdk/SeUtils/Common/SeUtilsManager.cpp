#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeUtilsManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlUtils/Common/SlUtilsAllocator.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"
#include <new>
#include <string.h>

// The utilities manager (its singleton) hands out render callbacks: nodes queued in its two counted arrays
// (m_frameCallbacks for one frame, m_callbacks until removed) get a message after the render traversal and after the
// display lists are rendered. It registers itself with the window manager for both.

SeUtilsManager* SeUtilsManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B4

// On opening, the utility library gets the engine's heap allocator (the scene graph cache's).
int SeUtilsManager::OnOpen()
{
	SlUtilsAllocator::ms_tCpuAllocator = g_SeSceneGraphCacheHeapAllocator;
	return 1;
}

void SeUtilsManager::OnPostManagersInitialised()
{
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[1].PushBack(this);   // after the display lists
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[0].PushBack(this);   // after the traversal
}

// a manager with both callback arrays empty (their constructors)
SeUtilsManager::SeUtilsManager()
{
}

SE_RTTI* SeUtilsManager::GetSE_RTTI() const  // 0x005778D0
{
	return &SeUtilsManager::m_SE_RTTI;
}

SE_RTTI* SeUtilsManager::GetSE_RTTIPtr() const
{
	return &SeUtilsManager::m_SE_RTTI;
}

SeManagerBase* SeUtilsManager::GetManager() const  // 0x005778E0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeUtilsManager::GetManagerListVisible()  // 0x00577900
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeUtilsManager::GetMetaFileSerialise() const  // 0x00577910
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeUtilsManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00577920
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Not in the original: a cube map's render task adds to the frame callbacks on the render thread while the main thread
// tells them and drops them. The lock covers the array, and the main thread takes the callbacks out before it tells them
// (one that queues a render task may wait for the render thread, which may want the lock); one added since waits for the
// next telling.
SlMutex g_SeUtils_frameCallbackLock;

static void SeUtilsManager_TellFrameCallbacks(SeNodeRefArray& callbacks, int id)
{
	SeNodeRefArray told;
	{
		const SlMutexLock lock(g_SeUtils_frameCallbackLock);
		if (callbacks.m_count == 0)
		{
			return;
		}
		told.m_count = callbacks.m_count;
		told.m_capacity = callbacks.m_capacity;
		told.m_ppItems = callbacks.m_ppItems;
		callbacks.m_count = 0;
		callbacks.m_capacity = 0;
		callbacks.m_ppItems = 0;
	}
	for (long i = 0; i < told.m_count; ++i)
	{
		SeMessageBase message;
		message.m_value = 0;
		message.m_kind = SeMessageKind_Class;
		message.m_id = id;
		message.m_group = 1;
		told.m_ppItems[i]->OnMessage(&message);
	}
}

// this frame's callbacks told the traversal is done, then dropped
void SeUtilsManager::OnPostOnRenderTraversal()
{
	SeUtilsManager_TellFrameCallbacks(m_frameCallbacks, kRenderCallback_PostTraversal);
}

// this frame's callbacks told the display lists are rendered, then dropped; then the lasting ones
void SeUtilsManager::OnPostRenderDisplayLists()
{
	SeUtilsManager_TellFrameCallbacks(m_frameCallbacks, kRenderCallback_PostDisplayLists);
	for (unsigned long i = 0; i < static_cast<unsigned long>(InterlockedExchangeAdd(&m_callbacks.m_count, 0)); ++i)
	{
		SeMessageBase message;
		message.m_value = 0;
		message.m_kind = SeMessageKind_Class;
		message.m_id = kRenderCallback_PostDisplayLists;
		message.m_group = 1;
		m_callbacks.m_ppItems[i]->OnMessage(&message);
	}
}

// the callback arrays released (their destructors)
SeUtilsManager::~SeUtilsManager()
{
}

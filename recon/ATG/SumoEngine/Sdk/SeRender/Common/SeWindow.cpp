#include "SeCore/Common/SePtrBase.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeRTTI.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeMessageManager.h"

#include "SlModel/Common/SlPvsData.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCameraManager.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include <stdexcept>
#include <string.h>
#include <windows.h>
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderCommand.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SeWindowLetterboxWindowTask.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlSceneManager/Common/SlSceneTaskList.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererInitCommand.h"
#include "SeCore/Common/SeApp.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlAnimation/Common/SlEngineInitParams.h"
#include "SlSceneManager/Common/SlSceneManagerSettings.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonLib.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SeWindowCallbackData.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeWindowNodeCreationParams.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SeRender/Common/SeCamera.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "SlInput/Common/SlInput.h"
#include "SeRender/PcDx9/SeWindow_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "Game/PcDx9/PcGameSettings.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeWindowCameraPayload.h"

class SeDefinitionTextureNode;
class SlRuntimePrimRenderBuffer;

unsigned int* SeWindowManager::ms_pCombinedItemVisData;                            // 0x00BC40E0
unsigned int g_RemoveSceneFromWindowsHash;                                   // 0x00BC4120
unsigned int g_RemoveSceneFromWindowsHashGuard;                              // 0x00BC4124

// the manager's window lists (std::list<SePtr<SeWindowNode>>)
typedef ::std::list<SePtr<SeWindowNode> > SeWindowList;

SeWindowList* SeWindowManager::ms_pActiveRenderWindows;                     // 0x00BC40D0
SeWindowList* SeWindowManager::ms_pActiveRenderTaskWindows;                 // 0x00BC40CC (the render thread's copy)

namespace
{
	// Guessed: the names.
	enum
	{
		kAppCallback_Update = 1,
		kAppCallback_Render = 4
	};

	const unsigned int kMatrixStackDepth = 0x10;
	const unsigned int kSceneGraphCacheNodes = 0x3000;
	const unsigned int kCallbackListSize = 0x80;
}

unsigned int SeWindowManager::m_bPreClearBackBuffer;                         // 0x00BC40D8
float g_MouseRangeX = 1000.0f;                                        // 0x00B063CC  1000.0
float g_MouseRangeY = 1000.0f;                                        // 0x00B063D0  1000.0

// Each update: the combined visibility data, the scene graph cache (dumped when asked; the dirty parts
// cleaned unless the cache is held, flag 8: a dirty graph cleans everything), the nodes and world transforms
// updated, then every active, visible window that is not hidden (flags 1 and 4, not 0x20) with a camera: a
// window that follows the display (flag 0x1000 in its flags) gives its camera the display's aspect scaled by
// its own size and factor; a camera that is not in the graph updates its world transform itself; then the
// window's OnUpdate. The display's aspect is the default window's width and height, 1280 x 720 without one.

int g_SeWindowManager_DumpSceneGraphOnce;                           // 0x00BC40E4

SlMutex g_unknown00BC40F8;                                       // 0x00BC40F8

// A render task: when the manager's objects go, so do the frame's targets, the windows it remembers,
// the occlusion quad's resources and both window lists; the scene graph cache starts over.

SePtr<SeWindowNode> SeWindowManager::ms_pDefaultWindow;   // 0x00BC40E8 the default window
SePtr<SeWindowNode> SeWindowManager::m_pSelectedWindow;   // 0x00BC40F0 the window last made active
SlResPtr<SlMaterial2> SeWindowManager::m_pMaterial;   // 0x00BC4114 the occlusion query material
SlResPtr<SlVertexDeclaration> SeWindowManager::m_pVertexDeclaration;   // 0x00BC4118 the occlusion query vertices (position, colour)
SlResPtr<SlVertexDeclaration> SeWindowManager::m_pVertexDeclaration_PTC;   // 0x00BC411C position, colour, texture coordinates

SlSceneManager* SeWindowManager::ms_pSceneManager;                                 // 0x00BC40DC

SeWindowManager* SeWindowManager::ms_pSE_RTTI_SINGLETON;          // 0x00E9A3A4

SeWindowNode* SeWindowManager::ms_pActiveWindow;                  // 0x00BC40D4

// the renderer finishes its queue when the app changes state (presenting on the second shutdown pass only)
void SeWindowManager::OnRendererFlush(int event)
{
	switch (event)
	{
	case kRendererFlush_Created:
		SlRenderer::FlushQueue(0);
		break;
	case kRendererFlush_ShutdownPass1:
		SlRenderer::FlushQueue(1);
		break;
	case kRendererFlush_Deleted:
		SlRenderer::FlushQueue(0);
		break;
	}
}

// Windows only take scenes at the tail (AddChildTail); adding at the head does nothing.
void SeWindowNode::AddChildHead(const SePtr<SeGraphNode >&)
{
}

// the face or slice a render target is drawn to
void SeWindowNode::SetRenderTargetFaceOrSlice(unsigned int target, unsigned int face)
{
	if (target < 10)
	{
		m_renderTargetFaces[target] = face;
	}
}

// the base task list
int SeWindowNode::AddBaseRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>& task, const SlSceneRef<SlSceneTask>& after)
{
	SlSceneTaskList* const list = m_pBaseTaskList;
	return list != 0 ? list->InsertAfter(task, after) : 0;
}

void SeWindowNode::RemoveBaseRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>& task)
{
	SlSceneTaskList* const list = m_pBaseTaskList;
	if (list != 0)
	{
		list->Remove(task);
	}
}

int SeWindowNode::AddDeferredRenderTaskBefore(SlRenderContext&, const SlSceneRef<SlSceneTask>& task, const SlSceneRef<SlSceneTask>& before)
{
	SlSceneTaskList* const list = m_pTaskList;
	return list != 0 ? list->InsertBefore(task, before) : 0;
}

int SeWindowNode::AddDeferredRenderTaskAfter(SlRenderContext&, const SlSceneRef<SlSceneTask>& task, const SlSceneRef<SlSceneTask>& after)
{
	SlSceneTaskList* const list = m_pTaskList;
	return list != 0 ? list->InsertAfter(task, after) : 0;
}

void SeWindowNode::RemoveDeferredRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>& task)
{
	SlSceneTaskList* const list = m_pTaskList;
	if (list != 0)
	{
		list->Remove(task);
	}
}

void SeWindowNode::AddUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>& task)
{
	SlSceneTaskList* const list = m_pUserTaskList;
	if (list != 0)
	{
		list->Add(task);
	}
}

void SeWindowNode::RemoveUserRenderTask(SlRenderContext&, const SlSceneRef<SlSceneTask>& task)
{
	SlSceneTaskList* const list = m_pUserTaskList;
	if (list != 0)
	{
		list->Remove(task);
	}
}

SeWindowNodeCreationParams::SeWindowNodeCreationParams()
{
	m_backgroundColour[0] = SlColourStatic<SlColourfRGBA>::LIMEGREEN.m_v[0];
	m_backgroundColour[1] = SlColourStatic<SlColourfRGBA>::LIMEGREEN.m_v[1];
	m_backgroundColour[2] = SlColourStatic<SlColourfRGBA>::LIMEGREEN.m_v[2];
	m_backgroundColour[3] = SlColourStatic<SlColourfRGBA>::LIMEGREEN.m_v[3];
	m_pName = 0;
	m_pCamera = 0;
	m_renderMask = 1;
	m_extraRenderMask = 0x1000;
	m_platform0C = 0;
	m_rect.m_left = 0.0f;
	m_rect.m_top = 0.0f;
	m_rect.m_width = 1000.0f;
	m_rect.m_height = 1000.0f;
	m_deferred = 1;
	m_unknown5C = 1;
	m_enableRenderDebug = 1;
	m_unknown64 = 1;
	m_clearAll = 1;
	m_unknown6C = 1;
	m_unknown70 = 1;
	m_useRectAspect = 1;
	m_addRootScene = 1;
	m_useToneMapping = 1;
	m_userTasks = 0;
	m_notWidescreen = 0;
	m_hasDof = 0;
	OverideDefaults_Platform();
}

void SeWindowManager::SetPreRenderClearBackBuffer(unsigned int clear)
{
	SlRenderer::QueueFunctionTask(&SetPreRenderClearBackBuffer_Task, &clear, 4);
}

// a point in -1 .. 1 screen space taken to 0 .. the mouse range
void SeWindowNode::ToMouseRange(float* x, float* y) const
{
	*x = *x + 1.0f;
	*y = *y + 1.0f;
	*x = *x * 0.5f;
	*y = *y * 0.5f;
	*x = *x * g_MouseRangeX;
	*y = *y * g_MouseRangeY;
}

// The window is the active one while it renders: unless hidden, its render cache renders the
// scenes given to it or else its own.
void SeWindowNode::OnRender()
{
	SeWindowManager::ms_pActiveWindow = this;
	if (!m_bHidden)
	{
		m_renderCache.RenderScenes(m_pRenderScenes != 0 ? *m_pRenderScenes : m_scenes);
	}
	SeWindowManager::ms_pActiveWindow = 0;
}

float SeWindowManager_GetDefaultAspect()
{
	const SlTexture* const window = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
	unsigned int width = 1280;
	unsigned int height = 720;
	if (window != 0)
	{
		width = window->m_width;
		height = window->m_height;
	}
	return static_cast<float>(width) / static_cast<float>(height);
}

// SlSceneRef<SlSceneObject>'s release, out of line: a reference dropped; the last one hands the
// object on (OnRefCount0), destroys and frees it
void __fastcall SlRefCounted_Release(SlSceneObject** pointer)
{
	SlSceneRef<SlSceneObject>::Release(*pointer);
}

int SeWindowManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, kAppCallback_Update);
	SeApp::ms_pSingleton->AddCallback(this, kAppCallback_Render);
	SlRendererInitParams renderer;
	SlDisplayInitParams display;
	display.m_presentInterval = 0;
	SlAnimManagerInitParams anim;
	SlResourceDatabaseInitParams resources;
	SlEngineAllocatorParams allocators;
	SlSceneManagerSettings scene;
	SlSkeletonLibInitParams skeletons;
	PcGameSettings_ApplyToEngine(renderer, display, anim, resources, allocators, scene);
	m_displaySetup.SetDisplayFromApp(&renderer, &display, &anim);
	SlResourceDatabase::Init(resources);
	SlAnimManager::Init(&anim);
	skeletons.m_pAllocator = anim.m_pAllocator;
	skeletons.m_pAllocator04 = anim.m_pAllocator0C;
	SlSkeletonLib::Init(skeletons);
	SlRenderer::Init(renderer, display, SeApp_RenderInitCallback);
	SlSimdMath::SlMatrixStack::InitMatrixStack(static_cast<SlSimdMath::SlMatrix4*>(g_SlRenderAllocator.Alloc(kMatrixStackDepth * sizeof(SlSimdMath::SlMatrix4), 0x10)),
		kMatrixStackDepth);
	SlRenderer_SetAllocators(allocators);
	SlUserDefaultMaterial_QueueRegister();
	ms_pSceneManager = new (g_SlRenderAllocator.Alloc(sizeof(SlSceneManager), 0x10)) SlSceneManager();
	ms_pSceneManager->Init(scene);
	SlRenderer::Sync();
	SeSceneGraphCache_v25::Cache::Initialise(kSceneGraphCacheNodes);
	for (int i = 0; i < 2; ++i)
	{
		m_callbackObjects[i].Reserve(kCallbackListSize);
		m_callbackObjects[i].m_growStep = kCallbackListSize;
		m_callbackEntries[i].m_entries.Reserve(kCallbackListSize);
		m_callbackEntries[i].m_entries.m_growStep = kCallbackListSize;
	}
	return 1;
}

// The scene manager goes first, once the render thread has caught up with its shutdown; then the
// default materials, the renderer and the animation manager.
void SeWindowManager::OnClose()
{
	ms_pSceneManager->Shutdown();
	SlRenderer::Sync();
	// made in the render allocator (OnInit), so it goes back there
	SlSceneManager* const manager = ms_pSceneManager;
	if (manager != 0)
	{
		manager->~SlSceneManager();
		g_SlRenderAllocator.Free(manager);
	}
	SlUserDefaultMaterial_QueueUnregister();
	SlRenderer::Shutdown();
	SlAnimManager::Shutdown();
}

// Window callbacks: an object is registered once per callback type.
void SeWindowManager::RemoveWindowCallback(SlRenderContext&, int type, SeBaseClass* object)
{
	Se_TPointerArray<SeBaseClass >& objects = m_callbackObjects[type];
	if ((objects.GetSize() != 0 && objects.m_ppItems == 0) || objects.GetSize() == 0)
	{
		return;
	}
	unsigned int i = 0;
	while (objects[i] != object)
	{
		if (++i >= objects.GetSize())
		{
			return;
		}
	}
	if (objects.GetSize() != 0 && objects.m_ppItems == 0)
	{
		return;
	}
	SeBaseClass* const removed = objects[i];
	objects[i] = objects[objects.GetSize() - 1];
	objects[objects.GetSize() - 1] = 0;
	--objects.m_count;
	if (removed != 0)
	{
		// the last entry goes (the original's index is the count less one)
		m_callbackEntries[type].m_entries.RemoveAtSwap(m_callbackEntries[type].m_entries.m_count - 1);
	}
}

void SeWindowManager::AddWindowCallback(SlRenderContext&, int type, SeBaseClass* object)
{
	Se_TPointerArray<SeBaseClass >& objects = m_callbackObjects[type];
	if (objects.GetSize() == 0 || objects.m_ppItems != 0)
	{
		for (unsigned int i = 0; i < objects.GetSize(); ++i)
		{
			if (objects[i] == object)
			{
				if (objects[i] != 0)
				{
					return;
				}
				break;
			}
		}
	}
	objects.Add(object);

	m_callbackEntries[type].m_entries.Add();
}

void SeWindowNode::SetRenderTarget(unsigned int index, SePtr<SeDefinitionTextureNode > texture)
{
	m_renderTargets[index] = texture;
}

void SeWindowNode::SetCamera(SePtr<SeInstanceCameraNode > camera)
{
	m_pCamera = camera;
}

// A long way down the update order (priority 50).

SeWindowManager::SeWindowManager()
	: m_displaySetup(this)
{
	m_iPriority = 0x32;
}

SE_RTTI* SeWindowManager::GetSE_RTTI() const  // 0x0053FB80
{
	return &SeWindowManager::m_SE_RTTI;
}

SE_RTTI* SeWindowManager::GetSE_RTTIPtr() const
{
	return &SeWindowManager::m_SE_RTTI;
}

SeManagerBase* SeWindowManager::GetManager() const  // 0x0053FB90
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeWindowManager::GetManagerListVisible()  // 0x0053FBB0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeWindowManager::GetMetaFileSerialise() const  // 0x0053FBC0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeWindowManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053FBD0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeWindowManager::~SeWindowManager()
{
}

int SeWindowManager::OnCreateObjects()
{
	ms_pActiveRenderWindows = new SeWindowList();
	ms_pActiveRenderTaskWindows = new SeWindowList();
	SlRenderer::AddRenderTask(this, &SeWindowManager::CreateObjects_Task, 0, 0);
	return 1;
}

void SeWindowManager::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &SeWindowManager::DestroyActiveWindows_Task, 0, 0);
}

// The update thread's render pass: a dirty render cache is cleaned; each active window becomes
// render-active (bit 0x100000) or, once it no longer is, is deactivated; the render-active
// windows with a camera render. The managers' post traversal step, the render thread's frame
// task (with the runtime primitives' finished buffer), the managers' post display list step, then
// the renderer and the animation manager are synchronised.

void SeWindowManager::OnRender()
{
	using SeSceneGraphCache_v25::Cache;
	if ((SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags & 8) == 0 && (SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags & 4) != 0)
	{
		Cache::DoCleanRender();
	}
	for (SeWindowList::const_iterator it = ms_pActiveRenderWindows->begin(); it != ms_pActiveRenderWindows->end(); ++it)
	{
		SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		if (((~flags & SeNodeBaseFlag_DisableThisRender) | (flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_RenderActive))) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_DisableThisRender))
		{
			window->m_nodeFlags |= SeNodeBaseFlag_RenderActive;
		}
		else if (((~flags & SeNodeBaseFlag_DisableThisRender) | (flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender))) != (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_DisableThisRender) && (flags & SeNodeBaseFlag_RenderActive) != 0)
		{
			window->OnDeactivateRender();
		}
		const unsigned int now = window->m_nodeFlags;
		if (((~now & SeNodeBaseFlag_DisableThisRender) | (now & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender))) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_DisableThisRender) && window->m_pCamera.Get() != 0)
		{
			window->OnRender();
		}
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_managerLists[0].m_count, 0)); ++i)
	{
		static_cast<SeManagerBase*>(m_managerLists[0].m_ppItems[i])->OnPostOnRenderTraversal();
	}
	SlRuntimePrimRenderBuffer* buffer = SlRuntimePrim::EndWrite();
	SlRenderer::AddRenderTask(this, &SeWindowManager::RenderTaskRenderDisplayLists, &buffer, sizeof(buffer));
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_managerLists[1].m_count, 0)); ++i)
	{
		static_cast<SeManagerBase*>(m_managerLists[1].m_ppItems[i])->OnPostRenderDisplayLists();
	}
	SlRenderer::Sync();
	SlAnimManager::EndSync();
}

// the visibility bits of every shown window with a camera, ORed together (all set when a
// window has no visibility slot or the data is being rebuilt)
void SeWindowManager::UpdateCombinedItemVisData()
{
	const SlPvsData* const vis = g_SeVisibilityData;
	if (vis == 0)
	{
		if (ms_pCombinedItemVisData != 0)
		{
			SlGlobalFree(ms_pCombinedItemVisData, 0);
			ms_pCombinedItemVisData = 0;
		}
		return;
	}
	const unsigned int words = vis->m_wordsPerViewport;
	if (ms_pCombinedItemVisData == 0)
	{
		ms_pCombinedItemVisData = static_cast<unsigned int*>(SlGlobalMalloc(words * 4, 0x20, 0, 1));
	}
	unsigned int* const combinedEnd = ms_pCombinedItemVisData + words;
	bool first = true;
	const SeWindowList::const_iterator end = ms_pActiveRenderWindows->end();
	for (SeWindowList::const_iterator it = ms_pActiveRenderWindows->begin(); it != end; ++it)
	{
		const SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		if (((~flags & SeNodeBaseFlag_DisableThisUpdate) | (flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) != (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_DisableThisUpdate) || window->m_bUserTasks || window->m_pCamera.Get() == 0)
		{
			continue;
		}
		const int slot = window->m_pvsVolume;
		const unsigned int* source = 0;
		if (slot != -1 && vis->m_visibilityOff == 0)
		{
			source = vis->m_pVisibilityBits + words * slot;
		}
		if (source == 0)
		{
			memset(ms_pCombinedItemVisData, 0xFF, words * 4);
			return;
		}
		if (first)
		{
			memcpy(ms_pCombinedItemVisData, source, words * 4);
			first = false;
		}
		else
		{
			for (unsigned int* out = ms_pCombinedItemVisData; out != combinedEnd; ++out, ++source)
			{
				*out |= *source;
			}
		}
	}
}

int SeWindowNode::HasScene(SePtr<SeInstanceSceneNode > scene)
{
	const SeSceneGraphCache_v25::SceneList::const_iterator end = m_scenes.end();
	for (SeSceneGraphCache_v25::SceneList::const_iterator it = m_scenes.begin(); it != end; ++it)
	{
		if (it->Get() == scene.Get())
		{
			return 1;
		}
	}
	return 0;
}

int SeWindowNode::OnScheduledForDeletion()
{
	m_nodeFlags &= ~SeNodeBaseFlag_RenderActive;
	SlRenderer::AddRenderTask(this, &SeWindowNode::OnDeleteWindowTask, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

int SeWindowNode::OnCreatedObjectFromFile()
{
	return 1;
}

// Guessed: the name. Every window node in the manager's tree: an empty call on its member at +0xF8
// (nothing happens).
void SeWindowManager::OnLevelUnloaded()
{
	SeSceneGraphCache_v25::Cache::ReAllocateMemory();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		SeManagedNode* const instance = node->second;
		if (instance->DerivesFrom(SeWindowNode::m_SE_RTTI))
		{
			static_cast<SeWindowNode*>(instance)->m_renderCache.ReAllocateMemory();
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void SeWindowManager::OnUpdate()
{
	using SeSceneGraphCache_v25::Cache;
	UpdateCombinedItemVisData();
	if (SeSceneGraphCache_v25::Cache::ms_bDumpSceneGraph)
	{
		Cache::DebugDump(3);
	}
	const unsigned int dirty = SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags;
	if ((dirty & 8) == 0)
	{
		if ((dirty & 1) != 0)
		{
			Cache::DoCleanUpdate();
			Cache::DoCleanRender();
			Cache::DoCleanGraph();
		}
		if ((SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags & 2) != 0)
		{
			Cache::DoCleanUpdate();
		}
		if ((SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags & 4) != 0)
		{
			Cache::DoCleanRender();
		}
	}
	if (g_SeWindowManager_DumpSceneGraphOnce != 0)
	{
		Cache::DebugDump(0);
		g_SeWindowManager_DumpSceneGraphOnce = 0;
	}
	Cache::UpdateNodes();
	Cache::UpdateWorldTransforms();
	for (SeWindowList::const_iterator it = ms_pActiveRenderWindows->begin(); it != ms_pActiveRenderWindows->end(); ++it)
	{
		SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		SeInstanceCameraNode* const camera = window->m_pCamera.Get();
		// 1 and 4 set, 0x20 clear, as the clear bits inverted merged with the set bits (0x00540436)
		if ((((~flags & SeNodeBaseFlag_DisableThisUpdate) | (flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) ^ (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_DisableThisUpdate)) != 0 || camera == 0)
		{
			continue;
		}
		if (window->m_bAutoAspectCamera)
		{
			const float size = window->m_rect.m_width / window->m_rect.m_height;
			camera->SetAspect(SeWindowManager_GetDefaultAspect() * size * window->m_aspectScale);
		}
		// the camera read from the window again after the aspect (0x00540491)
		const SeGraphNode* const parent = window->m_pCamera.Get()->GetParent().Get();
		if (parent == 0)
		{
			window->m_pCamera.Get()->OnUpdateWorldTransform();
		}
		window->OnUpdate();
	}
}

void SeWindowNode::UpdateRenderThreadCamera(SePtr<SeInstanceCameraNode > camera)
{
	SeWindowCameraPayload* const payload = SeQueueMemberRenderCommand<SeWindowNode, SeWindowCameraPayload>(this, &SeWindowNode::OnUpdateCameraTask);
	const SeInstanceCameraNode* const node = camera.Get();
	if (!node->m_cameraFlags.m_perspective)
	{
		payload->m_projection = 1;
		const float height = node->m_height;
		payload->m_aspect = height / node->m_width;
		payload->m_fovY = node->m_height;
	}
	else
	{
		payload->m_projection = 0;
		payload->m_aspect = node->m_aspect;
		payload->m_fovY = node->m_fov * kDegreesToRadians;
	}
	payload->m_near = node->m_nearPlane;
	payload->m_far = node->m_farPlane;
	SlSimdMath::CopyMatrix(payload->m_matrix, node->m_View);
	RenderCommand_Submit(payload);
}

// the window's own time, wrapped so a float keeps its precision, then the camera for this frame

void SeWindowNode::OnUpdate()
{
	m_time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * m_speed + m_time;
	if (m_time > 100000.0f)
	{
		m_time = m_time - 100000.0f;
	}
	SeInstanceCameraNode* const camera = m_pCamera.Get();
	camera->BuildCameraMatrices();
	UpdateRenderThreadCamera(camera);
}

// Scenes and the active window list.
void SeWindowNode::AddScene(SePtr<SeInstanceSceneNode > scene)
{
	SeInstanceSceneNode* const node = scene.Get();
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Transform, 0);
	m_scenes.push_back(scene);

	const SeGraphNode* const parent = scene->GetParent().Get();
	if (parent != 0)
	{
		const unsigned int slot = parent->m_cacheIndex;
		if (slot != 0)
		{
			SeSceneGraphCache_v2::ms_tDirtyFlags.m_tGraph.SetBit(slot);
		}
	}
	else
	{
		SeSceneGraphCache_v2::ms_tDirtyFlags.m_tGraph.SetBit(0);
	}
	SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags |= 1;
}

int SeWindowManager::AddActiveWindowHead(SePtr<SeWindowNode > window)
{
	ms_pActiveRenderWindows->push_front(window);
	const int count = static_cast<int>(ms_pActiveRenderWindows->size());
	window.Get()->m_refCount.Increment();       // the render thread's reference
	SlRenderer::QueueFunctionTask(&AddActiveWindowHead_Task, window.Get(), 0);
	return count;
}

int SeWindowManager::AddActiveWindow(SePtr<SeWindowNode > window)
{
	ms_pActiveRenderWindows->push_back(window);
	const int count = static_cast<int>(ms_pActiveRenderWindows->size());
	window.Get()->m_refCount.Increment();
	SlRenderer::QueueFunctionTask(&AddActiveWindow_Task, window.Get(), 0);
	return count;
}

void SeWindowNode::AddChildTail(const SePtr<SeGraphNode >& child)
{
	AddScene(SePtr<SeInstanceSceneNode >(static_cast<SeInstanceSceneNode*>(child.Get())));
}

void SeWindowNode::OnDelete()
{
	SeWindowLetterboxWindowTask* const letterbox = m_pLetterbox;
	if (letterbox != 0)
	{
		letterbox->ShutdownRenderable();
	}
	m_pRenderScenes = 0;
	m_scenes.clear();
	m_renderCache.Reset();
	SeInstanceNode::OnDelete();
}

// every window node (the manager's node tree, under its lock) that shows the scene drops it
void SeWindowManager::RemoveScene(SePtr<SeInstanceSceneNode > scene)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		SeWindowNode* const window = static_cast<SeWindowNode*>(node->second);
		if (window->DerivesFrom(SeWindowNode::m_SE_RTTI) != 0 && window->HasScene(scene) != 0)
		{
			// (removed through a copy of the reference, made at the call)
			window->m_scenes.remove(SePtr<SeInstanceSceneNode >(scene));
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void SeWindowManager::OnMessage(SeMessageBase* message)
{
	if ((g_RemoveSceneFromWindowsHashGuard & 1) == 0)
	{
		g_RemoveSceneFromWindowsHashGuard |= 1;
		g_RemoveSceneFromWindowsHash = FnvHashString("RemoveSceneFromWindows");
	}
	if (message->m_group != 1 || static_cast<unsigned int>(message->m_value) != g_RemoveSceneFromWindowsHash || message->m_pTarget.Get() == 0)
	{
		return;
	}
	const unsigned int id = SeInstanceSceneNode::m_SE_RTTI.m_classId;
	if (message->m_pTarget.Get()->DerivesFrom(id) != 0)
	{
		SeInstanceSceneNode* const scene = static_cast<SeInstanceSceneNode*>(message->m_pTarget.Get());
		const SePtr<SeInstanceSceneNode > keep(scene);
		RemoveScene(scene);
	}
}

int SeWindowManager::RemoveActiveWindow(SePtr<SeWindowNode > window)
{
	if (m_pSelectedWindow.Get() == window.Get())
	{
		m_pSelectedWindow = 0;
	}
	ms_pActiveRenderWindows->remove(window);
	const int count = static_cast<int>(ms_pActiveRenderWindows->size());
	window.Get()->m_refCount.Increment();
	SlRenderer::QueueFunctionTask(&RemoveActiveWindow_Task, window.Get(), 0);
	return count;
}

// The constructor: no flags, aspect scale 1, a 1000 x 1000 viewport at the origin, a grey (0.3)
// background, no camera, an empty scene list and node arrays, an identity matrix and the default
// camera (aspect 1.242, fov 15, near 0.1, far 20000, projection 1), no targets, the platform part, no PVS volume yet (PVS on),
// no tasks, shadow quality 3 off, target scale 1 (off); then render mask 0x1001 and the default
// flags (clear colour/depth/stencil, deferred, all render tasks).

SeWindowNode::SeWindowNode()
	: m_flags(0),
	m_aspectScale(1.0f),
	m_backgroundColour(0.3f, 0.3f, 0.3f, 1.0f),
	m_pRenderScenes(0),
	m_cameraAspect(1.242f),
	m_cameraFovY(15.0f),
	m_cameraNear(0.1f),
	m_cameraFar(20000.0f),
	m_cameraProjection(1),
	m_platform(*this),
	m_pvsVolume(-1),
	m_usePvs(1),
	m_pBaseTaskList(0),
	m_pTaskList(0),
	m_pUserTaskList(0),
	m_pLetterbox(0)
{
	m_rect.m_left = 0.0f;
	m_rect.m_top = 0.0f;
	m_rect.m_width = 1000.0f;
	m_rect.m_height = 1000.0f;
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(m_viewMatrix.row[0]);
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(m_viewMatrix.row[1]);
	SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(m_viewMatrix.row[2]);
	SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_viewMatrix.row[3]);
	m_renderMask = 0x1001;
	m_flags = (m_flags & 0xFEDBFFFF) | 0xBD007;
	for (int i = 0; i < 10; ++i)
	{
		m_renderTargetFaces[i] = 0;
	}
}

SE_RTTI* SeWindowNode::GetSE_RTTI() const  // 0x00541280
{
	return &SeWindowNode::m_SE_RTTI;
}

SE_RTTI* SeWindowNode::GetSE_RTTIPtr() const
{
	return &SeWindowNode::m_SE_RTTI;
}

SeManagerBase* SeWindowNode::GetManager() const  // 0x00541290
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeWindowNode::GetManagerListVisible()  // 0x005412B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeWindowNode::GetMetaFileSerialise() const  // 0x005412C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeWindowNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005412D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The platform part freed; the members go after.
SeWindowNode::~SeWindowNode()
{
	delete m_pLetterbox;
	m_pLetterbox = 0;
}

// SeWindowNode::Create: a window node from its creation parameters (named, its camera or the
// camera manager's debug one, the scene root's scene, its flags, colour and rect). A rect marked
// 16:9 (render mask bit 0) is fitted to the main window's shape around the screen's middle, with
// a letterbox task for the bars when it changes; the window's targets are made on the render
// thread from a copy of the parameters.

SeWindowNode* SeWindowNode::Create(const SeWindowNodeCreationParams& params)
{
	SeWindowNode* const node = SeCreateNode<SeWindowNode>();
	node->SetUidName(params.m_pName, 1);
	typedef SePtr<SeInstanceCameraNode> CameraPtr;
	node->m_pCamera = CameraPtr(params.m_pCamera != 0
		? CameraPtr(CameraPtr(params.m_pCamera))
		: CameraPtr(SeCameraManager::ms_pSE_RTTI_SINGLETON->GetDebugCamera()));
	node->m_bUnknownBit11 = params.m_unknown5C;
	node->m_platform0C = params.m_platform0C;
	if (params.m_addRootScene != 0)
	{
		node->AddScene(SePtr<SeInstanceSceneNode>(
			static_cast<SeInstanceSceneNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())));
	}
	node->m_bClearColourRGBA = params.m_clearAll;
	node->m_bClearDepth = params.m_unknown6C;
	node->m_bClearStencil = params.m_unknown70;
	node->m_backgroundColour = params.m_backgroundColour;
	node->m_bRenderDeferred = params.m_deferred;
	node->m_bEnableRenderDebug = params.m_enableRenderDebug;
	node->m_bUnknownBit20 = params.m_unknown64;
	if (params.m_enableRenderDebug != 0)
	{
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	}
	if (params.m_notWidescreen == 0)
	{
		node->m_rect.m_left = params.m_rect.m_left;
		node->m_rect.m_top = params.m_rect.m_top;
		node->m_rect.m_width = params.m_rect.m_width;
		node->m_rect.m_height = params.m_rect.m_height;
	}
	else
	{
		const SlTexture* const target = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
		const float x = static_cast<float>(target != 0 ? target->m_width : 0x500u) / g_MouseRangeX;
		const float y = static_cast<float>(target != 0 ? target->m_height : 0x2D0u) / g_MouseRangeY;
		float scale = x / y;
		scale = static_cast<float>(scale / static_cast<double>(16.0f / 9.0f));
		const float scaled = scale * 1000.0f;
		const float offset = (1000.0f - scaled) * 0.5f;
		const float height = params.m_rect.m_height * scale;
		const float top = scale * params.m_rect.m_top + offset;
		if ((params.m_renderMask & 1) != 0 && (params.m_rect.m_top != top || params.m_rect.m_height != height))
		{
			node->m_pLetterbox = new SeWindowLetterboxWindowTask(params.m_rect.m_top, top, params.m_rect.m_height, height);
			if (node->m_pLetterbox != 0)
			{
				node->m_pLetterbox->QueueCreatePrimitive();
			}
		}
		node->m_rect.m_left = params.m_rect.m_left;
		node->m_rect.m_top = top;
		node->m_rect.m_width = params.m_rect.m_width;
		node->m_rect.m_height = height;
	}
	node->m_renderMask = params.m_extraRenderMask | params.m_renderMask;
	node->m_bRenderTaskPostProcessing = params.m_useToneMapping;
	node->m_bUserTasks = params.m_userTasks;
	node->m_bAutoAspectCamera = params.m_useRectAspect;
	node->OnCommitCurrentStateToInitialState();
	node->m_bHasDOF = params.m_hasDof;
	node->m_settings = params;
	SlRenderer::AddRenderTask(node, &SeWindowNode::UpdateTargets_Task, &params, sizeof(params));
	return node;
}

// OnPostManagersInitialised: the "DefaultWindow" (the app's default window colour, black without
// an app; depth of field unless the display mode is 1) is made, marked (node flag 0x40000) and
// made active.
void SeWindowManager::OnPostManagersInitialised()
{
	SeWindowNodeCreationParams params;
	params.m_pName = "DefaultWindow";
	if (SeApp::ms_pSingleton != 0)
	{
		params.m_backgroundColour = SeApp::ms_pSingleton->m_settings.m_defaultWindowColour;
	}
	else
	{
		params.m_backgroundColour = SlColourfRGBA(0.0f, 0.0f, 0.0f, 1.0f);
	}
	params.m_hasDof = g_SlDisplay_isWidescreen != 1;
	ms_pDefaultWindow = SeWindowNode::Create(params);
	ms_pDefaultWindow.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	AddActiveWindow(ms_pDefaultWindow);
}

// A window leaving rendering hands its task lists to the render thread. The task does nothing on PC.

void SeWindowNode::OnDeactivateRender()
{
	SlRenderer::AddRenderTask(this, &SeWindowNode::OnDeactivateTaskList, 0, 0);
}

void SeWindowNode::OnDeactivateTaskList(SlRenderContext&, void*)
{
}
void SeWindowLetterboxWindowTask::Exit_Task(SlRenderContext&, void*)
{
	m_primitive = SlResPtr<SlPrimitive>();
}

void SlRenderer_GetQuadResources(SlResPtr<SlVertexDeclaration>& declaration, SlResPtr<SlMaterial2>& material)
{
	declaration = SlRenderer::ms_pClearVertexDeclaration;
	material = SlRenderer::ms_pClearMaterial;
}

void SeWindowLetterboxWindowTask::ShutdownRenderable()
{
	SlRenderer::AddRenderTask(this, &SeWindowLetterboxWindowTask::Exit_Task, 0, 0);
}

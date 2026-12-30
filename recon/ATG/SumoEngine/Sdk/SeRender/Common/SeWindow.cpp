#include "SeCore/Common/SePtrBase.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeWindow.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SlModel/Common/SlPvsData.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCameraManager.inl"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlRenderCommand.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SeWindowLetterboxWindowTask.h"
#include "SlCore/Common/SlMutex.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlSceneManager/Common/SlSceneTaskList.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlRendererInitCommand.h"
#include "SeCore/Common/SeApp.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlAnimation/Common/SlEngineInitParams.h"
#include "SlSceneManager/Common/SlSceneManagerSettings.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlSkeleton/Common/SlSkeletonLib.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SeWindowCallbackData.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeWindowNodeCreationParams.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SeCamera.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "SlCore/Common/SlColourf.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "SlInput/Common/SlInput.h"
#include "SeRender/PcDx9/SeWindow_Platform.h"
#include "SlRender/Common/SlRendererStatics.h"
#include "Game/PcDx9/PcGameSettings.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeWindowCameraPayload.h"
#include "SeEntity.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeInterpolation.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticle/Common/SeParticleReference.h"
#include <new>
#include <stdexcept>
#include <string.h>
#include <windows.h>

class SeDefinitionTextureNode;
class SlRuntimePrimRenderBuffer;

// the manager's window lists (std::list<SePtr<SeWindowNode>>)
typedef std::list<SePtr<SeWindowNode> > SeWindowList;

namespace
{
	// Guessed: the names.
	enum
	{
		kAppCallback_Update = 1,
		kAppCallback_Render = 4
	};

	const unsigned int kMatrixStackDepth = 16;
	const unsigned int kSceneGraphCacheNodes = 12288;
	const unsigned int kCallbackListSize = 128;
}

unsigned int* SeWindowManager::ms_pCombinedItemVisData;  // 0x00BC40E0
unsigned int SeWindowManager::ms_combinedItemVisWords;
unsigned int g_RemoveSceneFromWindowsHash;  // 0x00BC4120
unsigned int g_RemoveSceneFromWindowsHashGuard;  // 0x00BC4124

SeWindowList* SeWindowManager::ms_pActiveRenderWindows;  // 0x00BC40D0
SeWindowList* SeWindowManager::ms_pActiveRenderTaskWindows;  // 0x00BC40CC (the render thread's copy)

unsigned int SeWindowManager::m_bPreClearBackBuffer;  // 0x00BC40D8
float g_MouseRangeX = 1000.0f;  // 0x00B063CC
float g_MouseRangeY = 1000.0f;  // 0x00B063D0

// Each update: the combined visibility data, the scene graph cache (dumped when asked; the dirty parts
// cleaned unless the cache is held, flag 8: a dirty graph cleans everything), the nodes and world transforms
// updated, then every active, visible window that is not hidden (flags 1 and 4, not 0x20) with a camera: a
// window that follows the display (flag 0x1000 in its flags) gives its camera the display's aspect scaled by
// its own size and factor; a camera that is not in the graph updates its world transform itself; then the
// window's OnUpdate. The display's aspect is the default window's width and height, 1280 x 720 without one.

int g_SeWindowManager_DumpSceneGraphOnce;  // 0x00BC40E4

SlMutex g_unknown00BC40F8;  // 0x00BC40F8

// A render task: when the manager's objects go, so do the frame's targets, the windows it remembers,
// the occlusion quad's resources and both window lists; the scene graph cache starts over.

SePtr<SeWindowNode> SeWindowManager::ms_pDefaultWindow;  // 0x00BC40E8 the default window
SePtr<SeWindowNode> SeWindowManager::m_pSelectedWindow;  // 0x00BC40F0 the window last made active
SlResPtr<SlMaterial2> SeWindowManager::m_pMaterial;  // 0x00BC4114 the occlusion query material
SlResPtr<SlVertexDeclaration> SeWindowManager::m_pVertexDeclaration;  // 0x00BC4118 the occlusion query vertices (position, colour)
SlResPtr<SlVertexDeclaration> SeWindowManager::m_pVertexDeclaration_PTC;  // 0x00BC411C position, colour, texture coordinates

SlSceneManager* SeWindowManager::ms_pSceneManager;  // 0x00BC40DC

SeWindowManager* SeWindowManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A4

SeWindowNode* SeWindowManager::ms_pActiveWindow;  // 0x00BC40D4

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
void SeWindowNode::AddChildHead(const SePtr<SeGraphNode>&)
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
	m_renderMask = SlSceneLayer_View0;
	m_extraRenderMask = 0x1000;
	m_platform0C = 0;
	m_rect.m_left = 0.0f;
	m_rect.m_top = 0.0f;
	m_rect.m_width = 1000.0f;
	m_rect.m_height = 1000.0f;
	m_deferred = 1;
	m_unknown5C = 1;
	m_enableRenderDebug = 1;
	m_renderUnkeyedPrims = 1;
	m_clearAll = 1;
	m_clearDepth = 1;
	m_clearStencil = 1;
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
	SlRenderer::QueueFunctionTask(&SetPreRenderClearBackBuffer_Task, &clear, sizeof(clear));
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
	SlSimdMath::SlMatrixStack::InitMatrixStack(static_cast<SlSimdMath::SlMatrix4*>(g_SlRenderAllocator.Alloc(kMatrixStackDepth * sizeof(SlSimdMath::SlMatrix4), 16)),
		kMatrixStackDepth);
	SlRenderer_SetAllocators(allocators);
	SlUserDefaultMaterial_QueueRegister();
	ms_pSceneManager = new (g_SlRenderAllocator.Alloc(sizeof(SlSceneManager), 16)) SlSceneManager();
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
	// made in the render allocator (OnOpen), so it goes back there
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
	Se_TPointerArray<SeBaseClass>& objects = m_callbackObjects[type];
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
		// the last entry goes (its index is the count less one)
		m_callbackEntries[type].m_entries.RemoveAtSwap(m_callbackEntries[type].m_entries.m_count - 1);
	}
}

void SeWindowManager::AddWindowCallback(SlRenderContext&, int type, SeBaseClass* object)
{
	Se_TPointerArray<SeBaseClass>& objects = m_callbackObjects[type];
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

void SeWindowNode::SetRenderTarget(unsigned int index, SePtr<SeDefinitionTextureNode> texture)
{
	m_renderTargets[index] = texture;
}

void SeWindowNode::SetCamera(SePtr<SeInstanceCameraNode> camera)
{
	m_pCamera = camera;
}

// A long way down the update order (priority 50).
SeWindowManager::SeWindowManager()
	: m_displaySetup(this)
{
	m_iPriority = 50;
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
		if (((~flags & SeNodeBaseFlag_DisableThisRender) |
			(flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_RenderActive))) == (SeNodeBaseFlag_Enabled |
			SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_DisableThisRender))
		{
			window->SetFlagBits(SeNodeBaseFlag_RenderActive);
		}
		else if (((~flags & SeNodeBaseFlag_DisableThisRender) |
			(flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender))) != (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender |
			SeNodeBaseFlag_DisableThisRender) && (flags & SeNodeBaseFlag_RenderActive) != 0)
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
	const unsigned int words = vis->m_wordsPerVolume;
	// (the size check is not in the original: the buffer was kept when one track's data replaced another's without an
	// update between them, and written past its end if the new track has more items)
	if (ms_pCombinedItemVisData != 0 && ms_combinedItemVisWords != words)
	{
		SlGlobalFree(ms_pCombinedItemVisData, 0);
		ms_pCombinedItemVisData = 0;
	}
	if (ms_pCombinedItemVisData == 0)
	{
		ms_combinedItemVisWords = words;
		ms_pCombinedItemVisData = static_cast<unsigned int*>(SlGlobalMalloc(words * sizeof(unsigned int), 32, 0, 1));
	}
	unsigned int* const combinedEnd = ms_pCombinedItemVisData + words;
	bool first = true;
	const SeWindowList::const_iterator end = ms_pActiveRenderWindows->end();
	for (SeWindowList::const_iterator it = ms_pActiveRenderWindows->begin(); it != end; ++it)
	{
		const SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		if (((~flags & SeNodeBaseFlag_DisableThisUpdate) |
			(flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) != (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate |
			SeNodeBaseFlag_DisableThisUpdate) || window->m_bUserTasks || window->m_pCamera.Get() == 0)
		{
			continue;
		}
		const int slot = window->m_pvsVolume;
		const unsigned int* source = 0;
		// (the upper limit is not in the original: the volume may still be the last track's, SeWindowNode::UpdatePvsVolume)
		if (slot != -1 && slot < static_cast<int>(vis->m_volumeCount) && vis->m_visibilityOff == 0)
		{
			source = vis->m_pVisibilityBits + words * slot;
		}
		if (source == 0)
		{
			memset(ms_pCombinedItemVisData, 0xFF, words * sizeof(unsigned int));
			return;
		}
		if (first)
		{
			memcpy(ms_pCombinedItemVisData, source, words * sizeof(unsigned int));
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

int SeWindowNode::HasScene(SePtr<SeInstanceSceneNode> scene)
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
	ClearFlagBits(SeNodeBaseFlag_RenderActive);
	SlRenderer::AddRenderTask(this, &SeWindowNode::OnDeleteWindowTask, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

int SeWindowNode::OnCreatedObjectFromFile()
{
	return 1;
}

// Guessed: the name. Reallocates the scene graph cache's memory, then every window node's render cache.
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

// Uncapped frame rate (not in the original game): each window's camera at its last two ticks, and the blend
// between them sent to the render thread on every display frame. Gameplay keeps reading the tick camera.
namespace
{
	// the camera values blended besides the world matrix
	enum
	{
		kCameraFov,
		kCameraAspect,
		kCameraNear,
		kCameraFar,
		kCameraWidth,
		kCameraHeight,
		kCameraValueCount
	};

	struct SeWindowCameraBlend
	{
		SlSimdMath::SlMatrix4 m_prevWorld;
		SlSimdMath::SlMatrix4 m_currWorld;
		float m_prev[kCameraValueCount];
		float m_curr[kCameraValueCount];
		const SeWindowNode* m_pWindow;
		const SeInstanceCameraNode* m_pCamera;
		unsigned int m_tick;
		unsigned int m_snapTick;
		unsigned int m_snapPending;  // SeWindowManager_SnapCamera: the next record is a cut
		// the last tick the window recorded its camera (m_tick is the last that changed it), and the
		// ticks the blend spans: 1, or a 60 Hz tick's for a camera that only moves in the 60 Hz update (the race
		// intro's, physics stopped), so it moves on through the tick as it does at 60 Hz
		unsigned int m_seenTick;
		unsigned int m_span;
		unsigned int m_moves;  // SeWindowManager_CameraMoves: the last tick's change is a move, however far
		// the window's clock at its last two ticks, and the last (SeWindowNode::OnUpdate). Doubles: a tick's
		// step is lost in a float after some hours
		double m_prevTime;
		double m_currTime;
		unsigned int m_timeTick;
	};

	const unsigned int kSeWindowCameraBlendCount = 8;
	SeWindowCameraBlend g_SeWindow_CameraBlend[kSeWindowCameraBlendCount];
	const SeInstanceCameraNode* g_SeWindow_movingCamera = 0;  // SeWindowManager_CameraMoves: the camera, and the tick
	unsigned int g_SeWindow_movingTick = 0;

	// each window's camera as the display frame being built draws it (SeWindowManager_UseFrameCameras): set as the blend is
	// sent, for the frame numbered m_frame (SeTickRate::g_frameSerial once the frame's interpolation has counted it)
	struct SeWindowFrameCamera
	{
		SlSimdMath::SlMatrix4 m_world;
		SlSimdMath::SlMatrix4 m_view;
		SlSimdMath::SlMatrix4 m_projection;
		SlSimdMath::SlMatrix4 m_viewProjection;
		float m_values[kCameraValueCount];
		const SeWindowNode* m_pWindow;
		SeInstanceCameraNode* m_pCamera;
		unsigned int m_frame;
	};
	SeWindowFrameCamera g_SeWindow_FrameCameras[kSeWindowCameraBlendCount];

	void SeWindowCamera_SetValues(SeInstanceCameraNode* camera, const float* values)
	{
		camera->m_fov = values[kCameraFov];
		camera->m_aspect = values[kCameraAspect];
		camera->m_nearPlane = values[kCameraNear];
		camera->m_farPlane = values[kCameraFar];
		camera->m_width = values[kCameraWidth];
		camera->m_height = values[kCameraHeight];
	}

	void SeWindowCamera_Values(const SeInstanceCameraNode* camera, float* values)
	{
		values[kCameraFov] = camera->m_fov;
		values[kCameraAspect] = camera->m_aspect;
		values[kCameraNear] = camera->m_nearPlane;
		values[kCameraFar] = camera->m_farPlane;
		values[kCameraWidth] = camera->m_width;
		values[kCameraHeight] = camera->m_height;
	}

	SeWindowCameraBlend* SeWindowCamera_Find(const SeWindowNode* window)
	{
		for (unsigned int i = 0; i < kSeWindowCameraBlendCount; ++i)
		{
			if (g_SeWindow_CameraBlend[i].m_pWindow == window)
			{
				return &g_SeWindow_CameraBlend[i];
			}
		}
		return 0;
	}

	// the window built its camera for this tick (SeWindowNode::OnUpdate), or a tick moved it
	// (fast: SeWindowManager_RecordFastTick). A tick that left the camera as it was keeps the blend, so a camera
	// moved only by the 60 Hz update blends over the whole 60 Hz tick (m_span) instead of over its last tick
	void SeWindowCamera_Record(const SeWindowNode* window, const SeInstanceCameraNode* camera, bool fast)
	{
		const unsigned int tick = SeTickRate::g_simTick;
		SeWindowCameraBlend* blend = SeWindowCamera_Find(window);
		if (fast && blend != 0 && blend->m_pCamera == camera && blend->m_snapPending == 0 && blend->m_seenTick == tick - 1 &&
			memcmp(&blend->m_currWorld, &camera->m_world, sizeof(blend->m_currWorld)) == 0)
		{
			float values[kCameraValueCount];
			SeWindowCamera_Values(camera, values);
			if (memcmp(values, blend->m_curr, sizeof(values)) == 0)
			{
				blend->m_seenTick = tick;
				return;
			}
		}
		bool snap = false;
		if (blend == 0)
		{
			// a free slot, else the one updated longest ago
			blend = &g_SeWindow_CameraBlend[0];
			for (unsigned int i = 0; i < kSeWindowCameraBlendCount; ++i)
			{
				SeWindowCameraBlend& slot = g_SeWindow_CameraBlend[i];
				if (slot.m_pWindow == 0)
				{
					blend = &slot;
					break;
				}
				if (tick - slot.m_tick > tick - blend->m_tick)
				{
					blend = &slot;
				}
			}
			blend->m_pWindow = window;
			snap = true;
			SeTickRate::g_statCamSnapFlags |= 1;
		}
		else if (blend->m_pCamera != camera || (blend->m_seenTick != tick && blend->m_seenTick != tick - 1) || blend->m_snapTick == tick ||
			blend->m_snapPending != 0)
		{
			// another camera, a window that skipped ticks, or a cut
			snap = true;
			SeTickRate::g_statCamSnapFlags |= (blend->m_pCamera != camera ? 2u : 0u) |
				(blend->m_seenTick != tick && blend->m_seenTick != tick - 1 ? 4u : 0u)
				| (blend->m_snapTick == tick ? 8u : 0u) | (blend->m_snapPending != 0 ? 16u : 0u);
		}
		// the 60 Hz update moving a camera the ticks since the last 60 Hz tick left still: over the whole tick
		const unsigned int still = tick - blend->m_tick;
		const unsigned int perBase = SeTickRate::TicksPerBaseTick();
		blend->m_span = !snap && !fast && blend->m_tick != tick && still > 1 && still <= perBase ? still : 1;
		blend->m_seenTick = tick;
		if (snap)
		{
			++SeTickRate::g_statCamSnaps;
		}
		blend->m_snapPending = 0;
		blend->m_moves = camera == g_SeWindow_movingCamera && tick == g_SeWindow_movingTick ? 1u : 0u;
		if (blend->m_tick != tick || snap)
		{
			SlSimdMath::CopyMatrix(blend->m_prevWorld, blend->m_currWorld);
			memcpy(blend->m_prev, blend->m_curr, sizeof(blend->m_prev));
		}
		blend->m_pCamera = camera;
		blend->m_tick = tick;
		SlSimdMath::CopyMatrix(blend->m_currWorld, camera->m_world);
		SeWindowCamera_Values(camera, blend->m_curr);
		if (blend->m_span > 1 && memcmp(&blend->m_prevWorld, &blend->m_currWorld, sizeof(blend->m_currWorld)) == 0 &&
			memcmp(blend->m_prev, blend->m_curr, sizeof(blend->m_curr)) == 0)
		{
			blend->m_span = 1;  // still: nothing to blend
		}
		if (snap)
		{
			SlSimdMath::CopyMatrix(blend->m_prevWorld, blend->m_currWorld);
			memcpy(blend->m_prev, blend->m_curr, sizeof(blend->m_prev));
			blend->m_snapTick = tick;
		}
	}

	// the camera of the window for this display frame: the view from the blended world (the engine's own
	// BuildCameraMatrices, the node's world swapped in and out around it) and the blended projection values,
	// written as UpdateRenderThreadCamera writes them
	void SeWindowCamera_Send(SeWindowNode* window, SeInstanceCameraNode* camera, const SeWindowCameraBlend& blend, float alpha)
	{
		SlSimdMath::SlMatrix4 world;
		float* const worldFloats = &world.row[0].X();
		if (SeInterpolation::BlendWorld(&blend.m_prevWorld.row[0].X(), &blend.m_currWorld.row[0].X(), alpha, worldFloats, false, blend.m_moves != 0) ==
			SeInterpolation::BlendResult_Snapped)
		{
			// a cut on the same camera (a trackside shot changing): the new shot's lens at once too
			alpha = 1.0f;
			++SeTickRate::g_statCamCuts;
		}
		float values[kCameraValueCount];
		for (unsigned int i = 0; i < kCameraValueCount; ++i)
		{
			values[i] = alpha >= 1.0f ? blend.m_curr[i] : SeInterpolation::Lerp(blend.m_prev[i], blend.m_curr[i], alpha);
		}
		// the blended lens swapped in too (the view does not use it): the projection is then the one the render thread
		// builds from the payload, kept for SeWindowManager_UseFrameCameras
		SlSimdMath::SlMatrix4 saved;
		float savedValues[kCameraValueCount];
		SlSimdMath::CopyMatrix(saved, camera->m_world);
		SeWindowCamera_Values(camera, savedValues);
		SlSimdMath::CopyMatrix(camera->m_world, world);
		SeWindowCamera_SetValues(camera, values);
		SlSimdMath::SlMatrix4 view;
		SlSimdMath::SlMatrix4 projection;
		SlSimdMath::SlMatrix4 viewProjection;
		camera->BuildCameraMatrices(view, projection, viewProjection);
		const float viewFov = camera->GetViewFov();
		SlSimdMath::CopyMatrix(camera->m_world, saved);
		SeWindowCamera_SetValues(camera, savedValues);
		{
			SeWindowFrameCamera* frame = &g_SeWindow_FrameCameras[0];
			for (unsigned int i = 0; i < kSeWindowCameraBlendCount; ++i)
			{
				SeWindowFrameCamera& slot = g_SeWindow_FrameCameras[i];
				if (slot.m_pWindow == window)
				{
					frame = &slot;
					break;
				}
				if (slot.m_frame < frame->m_frame)
				{
					frame = &slot;
				}
			}
			frame->m_pWindow = window;
			frame->m_frame = SeTickRate::g_frameSerial + 1;  // the frame being built: counted after the cameras are sent
			SlSimdMath::CopyMatrix(frame->m_world, world);
			SlSimdMath::CopyMatrix(frame->m_view, view);
			SlSimdMath::CopyMatrix(frame->m_projection, projection);
			SlSimdMath::CopyMatrix(frame->m_viewProjection, viewProjection);
			memcpy(frame->m_values, values, sizeof(frame->m_values));
			frame->m_pCamera = camera;
		}

		SeWindowCameraPayload* const payload = SeQueueMemberRenderCommand<SeWindowNode, SeWindowCameraPayload>(window, &SeWindowNode::OnUpdateCameraTask);
		if (!camera->m_cameraFlags.m_perspective)
		{
			payload->m_projection = 1;
			payload->m_aspect = values[kCameraHeight] / values[kCameraWidth];
			payload->m_fovY = values[kCameraHeight];
		}
		else
		{
			payload->m_projection = 0;
			payload->m_aspect = values[kCameraAspect];
			payload->m_fovY = viewFov * kDegreesToRadians;
		}
		payload->m_near = values[kCameraNear];
		payload->m_far = values[kCameraFar];
		SlSimdMath::CopyMatrix(payload->m_matrix, view);
		RenderCommand_Submit(payload);
		++SeTickRate::g_statBlendSends;
	}
}

namespace
{
	void SeWindowCamera_SwapMatrix(SlSimdMath::SlMatrix4& a, SlSimdMath::SlMatrix4& b)
	{
		SlSimdMath::SlMatrix4 saved;
		SlSimdMath::CopyMatrix(saved, a);
		SlSimdMath::CopyMatrix(a, b);
		SlSimdMath::CopyMatrix(b, saved);
	}
}

void SeWindowManager_UseFrameCameras(bool use)
{
	for (unsigned int i = 0; i < kSeWindowCameraBlendCount; ++i)
	{
		// (each swapped with its node; swapped back in the opposite order, as two windows may share a camera)
		SeWindowFrameCamera& slot = g_SeWindow_FrameCameras[use ? i : kSeWindowCameraBlendCount - 1 - i];
		SeInstanceCameraNode* const camera = slot.m_pCamera;
		if (camera == 0 || slot.m_frame != SeTickRate::g_frameSerial)
		{
			continue;
		}
		SeWindowCamera_SwapMatrix(slot.m_world, camera->m_world);
		SeWindowCamera_SwapMatrix(slot.m_view, camera->m_View);
		SeWindowCamera_SwapMatrix(slot.m_projection, camera->m_Projection);
		SeWindowCamera_SwapMatrix(slot.m_viewProjection, camera->m_View_Projection);
		float values[kCameraValueCount];
		SeWindowCamera_Values(camera, values);
		SeWindowCamera_SetValues(camera, slot.m_values);
		memcpy(slot.m_values, values, sizeof(values));
	}
}

// the camera of a window is about to jump (a cut): the next camera it records, in this tick or a later one, is
// not blended into (as SeInterpolation::Set::Snap)
void SeWindowManager_SnapCamera(const SeWindowNode* window)
{
	SeWindowCameraBlend* const blend = SeWindowCamera_Find(window);
	if (blend != 0)
	{
		blend->m_snapPending = 1;
	}
}

void SeEntity_SnapInterpolationKey(void* key);
void SeParticleSystem_SnapInterpolationKey(void* key);
void SeParticleEmitter_SnapInterpolationKey(void* key);
void SeParticleReference_SnapInterpolationKey(void* key);
void SeLight_SnapInterpolationKey(void* key);
void SeParticleManager_Frame(unsigned int tick, float alpha);

void SeWindowManager_SnapTree(SeGraphNode* root)
{
	if (root == 0)
	{
		return;
	}
	// the tables are keyed by the node's address (single inheritance from SeGraphNode); other nodes are not in them
	SeEntity_SnapInterpolationKey(root);
	SeParticleSystem_SnapInterpolationKey(root);
	SeParticleEmitter_SnapInterpolationKey(root);
	SeParticleReference_SnapInterpolationKey(root);
	SeLight_SnapInterpolationKey(root);
	for (SeGraphNode* child = root->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
	{
		SeWindowManager_SnapTree(child);
	}
}

void SeWindowManager_CameraMoves(const SeInstanceCameraNode* camera)
{
	g_SeWindow_movingCamera = camera;
	g_SeWindow_movingTick = SeTickRate::g_simTick;
}

void SeWindowManager_SnapCameraNode(const SeInstanceCameraNode* camera)
{
	if (camera == 0)
	{
		return;
	}
	for (SeWindowList::const_iterator it = SeWindowManager::ms_pActiveRenderWindows->begin(); it != SeWindowManager::ms_pActiveRenderWindows->end(); ++it)
	{
		const SeWindowNode* const window = it->Get();
		if (window->m_pCamera.Get() == camera)
		{
			SeWindowManager_SnapCamera(window);
			++SeTickRate::g_statSnapCameras;
		}
	}
}

// called by the uncapped loop before each frame renders (SeApp::RunTickGroupFrame): every active window's camera and
// the entities that moved, g_alpha of the way from the previous tick to the last one
namespace
{
	struct SeRenderBehindData
	{
		float m_stepBehind;
		unsigned int m_tick;
		float m_alpha;
		float m_frameDt;
	};

	// sets SeTickRate::g_renderStepBehind, g_renderTick, g_renderAlpha and g_renderFrameDt on the render thread, in order with the frame's blended matrices
	class SeRenderBehindTask
	{
	public:
		void Set(SlRenderContext&, void* data)
		{
			const SeRenderBehindData* const times = static_cast<const SeRenderBehindData*>(data);
			SeTickRate::g_renderStepBehind = times->m_stepBehind;
			SeTickRate::g_renderTick = times->m_tick;
			SeTickRate::g_renderAlpha = times->m_alpha;
			SeTickRate::g_renderFrameDt = times->m_frameDt;
		}
	};
	SeRenderBehindTask g_SeRenderBehindTask;

	// each window's clock for the frame (the shaders' time, SlModelLibrary::SetTime): the window's time between its last
	// two ticks, so scrolling textures move every frame. Render thread only.
	struct SeWindowShownTime
	{
		const SeWindowNode* m_pWindow;
		float m_time;
	};
	SeWindowShownTime g_SeWindow_ShownTimes[8];
	unsigned int g_SeWindow_ShownSet[8];  // when each entry was last set (g_SeWindow_ShownCount)
	unsigned int g_SeWindow_ShownCount = 0;

	class SeWindowTimeTask
	{
	public:
		void Set(SlRenderContext&, void* data)
		{
			const SeWindowShownTime* const shown = static_cast<const SeWindowShownTime*>(data);
			// the window's entry, else the one set longest ago (windows are not told to the table when they go)
			unsigned int slot = 0;
			for (unsigned int i = 0; i < 8; ++i)
			{
				if (g_SeWindow_ShownTimes[i].m_pWindow == shown->m_pWindow)
				{
					slot = i;
					break;
				}
				if (g_SeWindow_ShownCount - g_SeWindow_ShownSet[i] > g_SeWindow_ShownCount - g_SeWindow_ShownSet[slot])
				{
					slot = i;
				}
			}
			g_SeWindow_ShownTimes[slot] = *shown;
			g_SeWindow_ShownSet[slot] = ++g_SeWindow_ShownCount;
		}
	};
	SeWindowTimeTask g_SeWindowTimeTask;
}

// render thread: the window's clock for this frame (the loop's, else the window's own)
float SeWindow_ShownTime(const SeWindowNode* window, float time)
{
	for (unsigned int i = 0; i < 8; ++i)
	{
		if (g_SeWindow_ShownTimes[i].m_pWindow == window)
		{
			return g_SeWindow_ShownTimes[i].m_time;
		}
	}
	return time;
}

// Not in the original: the lights that changed, blended (SeLight.cpp)
void SeLight_InterpolateRenderFrame(unsigned int tick, float alpha);

void (*g_SeWindowManager_GameFrame)(float offset) = 0;

void SeWindowManager_InterpolateRenderFrame()
{
	const float alpha = SeTickRate::g_alpha;
	const unsigned int tick = SeTickRate::g_simTick;
	for (SeWindowList::const_iterator it = SeWindowManager::ms_pActiveRenderWindows->begin(); it != SeWindowManager::ms_pActiveRenderWindows->end(); ++it)
	{
		SeWindowNode* const window = it->Get();
		SeInstanceCameraNode* const camera = window->m_pCamera.Get();
		const SeWindowCameraBlend* const blend = SeWindowCamera_Find(window);
		if (camera == 0 || blend == 0 || blend->m_pCamera != camera)
		{
			continue;
		}
		// a camera that was not built this tick is shown as it was last built; one moved only by the 60 Hz update
		// moves on through the ticks of its 60 Hz tick (m_span)
		float cameraAlpha = blend->m_tick == tick ? alpha : 1.0f;
		if (blend->m_span > 1 && tick - blend->m_tick < blend->m_span)
		{
			cameraAlpha = (static_cast<float>(tick - blend->m_tick) + alpha) / static_cast<float>(blend->m_span);
			++SeTickRate::g_statCamSpans;
		}
		SeWindowCamera_Send(window, camera, *blend, cameraAlpha);
	}
	SeInstanceEntityNode::InterpolateRenderFrame(tick, alpha);
	// the particles stepped to the frame's time, before the systems' blended
	// matrices: its render pass sends the tick's matrix when the scene's differs, as the 60 Hz tick's did
	SeParticleManager_Frame(tick, alpha);
	SeInstanceParticleSystemNode::InterpolateRenderFrame(tick, alpha);
	SeInstanceParticleReferenceNode::InterpolateRenderFrame(tick, alpha);
	SeInstanceEntityNode::SendJointFollowers(tick, alpha);
	SeLight_InterpolateRenderFrame(tick, alpha);
	// the frame is between two ticks: how far behind the newest physics step (the newest tick's end), and how far
	// past the 60 Hz tick (negative: behind it)
	SeRenderBehindData behindData;
	behindData.m_tick = tick;
	behindData.m_alpha = alpha;
	behindData.m_frameDt = SeTickRate::g_renderDt;
	behindData.m_stepBehind = (1.0f - alpha) / static_cast<float>(SeTickRate::g_rate);
	const float past = (static_cast<float>(static_cast<int>(tick - SeTickRate::g_slowTickSim)) - 1.0f + alpha) / static_cast<float>(SeTickRate::g_rate);
	SlRenderer::AddRenderTask(&g_SeRenderBehindTask, &SeRenderBehindTask::Set, &behindData, sizeof(behindData));
	SeTickRate::g_frameTick = tick;
	SeTickRate::g_frameAlpha = alpha;
	++SeTickRate::g_frameSerial;
	// the windows' clocks between their last two ticks (one that did not update in the last stands still)
	for (SeWindowList::const_iterator it = SeWindowManager::ms_pActiveRenderWindows->begin(); it != SeWindowManager::ms_pActiveRenderWindows->end(); ++it)
	{
		const SeWindowNode* const window = it->Get();
		SeWindowShownTime shown;
		shown.m_pWindow = window;
		const SeWindowCameraBlend* const blend = SeWindowCamera_Find(window);
		shown.m_time = blend != 0 && blend->m_timeTick == tick ?
			static_cast<float>(blend->m_prevTime + (blend->m_currTime - blend->m_prevTime) * static_cast<double>(alpha)) : window->m_time;
		SlRenderer::AddRenderTask(&g_SeWindowTimeTask, &SeWindowTimeTask::Set, &shown, sizeof(shown));
	}
	SeMaterialManager_InterpolateRenderFrame(alpha);
	SeInstanceEntityNode::InterpolateColours(past);
	if (g_SeWindowManager_GameFrame != 0)
	{
		g_SeWindowManager_GameFrame(past);
	}
}

// Not in the original: After a tick that does not end a 60 Hz tick
// (SeApp::RunTickGroupFrame), the world matrices of the nodes the step moved (racers, the camera) are brought up
// to date as the window manager's update does, so the step after reads them as it would after a whole update and the interpolation has
// the tick's state; each active window records its camera.
void SeWindowManager_RecordFastTick()
{
	using SeSceneGraphCache_v25::Cache;
	// the caches cleaned as the window manager's update cleans them (they only list the graph's nodes, so cleaning
	// them earlier changes nothing the update then sees)
	const unsigned int dirty = SeSceneGraphCache_v2::ms_tDirtyFlags.m_uFlags;
	if ((dirty & 7) != 0)
	{
		++SeTickRate::g_statFastSkipped;
		SeTickRate::g_statFastSkipFlags = dirty;
	}
	else
	{
		++SeTickRate::g_statFastRecorded;
	}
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
	Cache::UpdateWorldTransforms();
	for (SeWindowList::const_iterator it = SeWindowManager::ms_pActiveRenderWindows->begin(); it != SeWindowManager::ms_pActiveRenderWindows->end(); ++it)
	{
		SeWindowNode* const window = it->Get();
		const unsigned int flags = window->m_nodeFlags;
		SeInstanceCameraNode* const camera = window->m_pCamera.Get();
		if ((((~flags & SeNodeBaseFlag_DisableThisUpdate) |
			(flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) ^ (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate |
			SeNodeBaseFlag_DisableThisUpdate)) != 0 || camera == 0)
		{
			continue;
		}
		if (camera->GetParent().Get() == 0)
		{
			camera->OnUpdateWorldTransform();
		}
		SeWindowCamera_Record(window, camera, true);
	}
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
		// 1 and 4 set, 0x20 clear, as the clear bits inverted merged with the set bits
		if ((((~flags & SeNodeBaseFlag_DisableThisUpdate) |
			(flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) ^ (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate |
			SeNodeBaseFlag_DisableThisUpdate)) != 0 || camera == 0)
		{
			continue;
		}
		if (window->m_bAutoAspectCamera)
		{
			const float size = window->m_rect.m_width / window->m_rect.m_height;
			const float screen = SeWindowManager_GetDefaultAspect();
			camera->SetAspect(screen * size * window->m_aspectScale);
			// not in the original: a narrower screen than 16:9 keeps the width of the 16:9 view (GetViewFov)
			camera->m_tallerView = !window->m_bNoPresent && screen < 16.0f / 9.0f ? 16.0f / 9.0f / screen : 1.0f;
		}
		// the camera read from the window again after the aspect
		const SeGraphNode* const parent = window->m_pCamera.Get()->GetParent().Get();
		if (parent == 0)
		{
			window->m_pCamera.Get()->OnUpdateWorldTransform();
		}
		window->OnUpdate();
	}
}

void SeWindowNode::UpdateRenderThreadCamera(SePtr<SeInstanceCameraNode> camera)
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
		payload->m_fovY = node->GetViewFov() * kDegreesToRadians;
	}
	payload->m_near = node->m_nearPlane;
	payload->m_far = node->m_farPlane;
	SlSimdMath::CopyMatrix(payload->m_matrix, node->m_View);
	RenderCommand_Submit(payload);
}

// the window's own time, wrapped so a float keeps its precision, then the camera for this frame
// (not in the original: at every tick, the time by its share of the clock's step; the aiming reads the camera's
// matrices at each)
void SeWindowNode::OnUpdate()
{
	const double step = static_cast<double>(SeClockManager_EvenFrameTime()) * static_cast<double>(m_speed);
	SeWindowCameraBlend* const blend = SeWindowCamera_Find(this);
	// (no blend before the window's first record; a time set elsewhere goes on from there)
	double prev = blend != 0 && static_cast<float>(blend->m_currTime) == m_time ? blend->m_currTime : static_cast<double>(m_time);
	double time = prev + step;
	if (time > 100000.0)
	{
		time -= 100000.0;
		prev -= 100000.0;
	}
	m_time = static_cast<float>(time);
	if (blend != 0)
	{
		blend->m_prevTime = prev;
		blend->m_currTime = time;
		blend->m_timeTick = SeTickRate::g_simTick;
	}
	SeInstanceCameraNode* const camera = m_pCamera.Get();
	camera->BuildCameraMatrices();
	if (!SeTickRate::IsBaseTick())
	{
		return;  // recorded after every manager (SeWindowManager_RecordFastTick); the frames send the camera
	}
	UpdateRenderThreadCamera(camera);
	SeWindowCamera_Record(this, camera, false);
}

// Scenes and the active window list.
void SeWindowNode::AddScene(SePtr<SeInstanceSceneNode> scene)
{
	SeInstanceSceneNode* const node = scene.Get();
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Transform, 0);
	m_scenes.push_back(scene);

	SeSceneGraphCache_v2::DirtyGraph(scene->GetParent().Get());
}

int SeWindowManager::AddActiveWindowHead(SePtr<SeWindowNode> window)
{
	ms_pActiveRenderWindows->push_front(window);
	const int count = static_cast<int>(ms_pActiveRenderWindows->size());
	window.Get()->m_refCount.Increment();       // the render thread's reference
	SlRenderer::QueueFunctionTask(&AddActiveWindowHead_Task, window.Get(), 0);
	return count;
}

int SeWindowManager::AddActiveWindow(SePtr<SeWindowNode> window)
{
	ms_pActiveRenderWindows->push_back(window);
	const int count = static_cast<int>(ms_pActiveRenderWindows->size());
	window.Get()->m_refCount.Increment();
	SlRenderer::QueueFunctionTask(&AddActiveWindow_Task, window.Get(), 0);
	return count;
}

void SeWindowNode::AddChildTail(const SePtr<SeGraphNode>& child)
{
	AddScene(SePtr<SeInstanceSceneNode>(static_cast<SeInstanceSceneNode*>(child.Get())));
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
void SeWindowManager::RemoveScene(SePtr<SeInstanceSceneNode> scene)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		SeWindowNode* const window = static_cast<SeWindowNode*>(node->second);
		if (window->DerivesFrom(SeWindowNode::m_SE_RTTI) != 0 && window->HasScene(scene) != 0)
		{
			// (removed through a copy of the reference, made at the call)
			window->m_scenes.remove(SePtr<SeInstanceSceneNode>(scene));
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
		const SePtr<SeInstanceSceneNode> keep(scene);
		RemoveScene(scene);
	}
}

int SeWindowManager::RemoveActiveWindow(SePtr<SeWindowNode> window)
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
	m_renderMask = SlSceneLayer_View0 | SlSceneLayer_Light0;
	m_bClearColourRGBA = 1;
	m_bClearDepth = 1;
	m_bClearStencil = 1;
	m_bAutoAspectCamera = 1;
	m_bRenderTaskDeferred = 1;
	m_bRenderTaskForward = 1;
	m_bRenderTaskShadowMaps = 1;
	m_bRenderTaskPostProcessing = 1;
	m_bForceRenderWireFrame = 0;
	m_bUseSceneManagerTasks = 1;
	m_bNoPresent = 0;
	m_bHidden = 0;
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

// Not in the original (SeWindow.h).
void SeWindowNode::ModifyWindowFlags(unsigned int set, unsigned int clear)
{
	volatile LONG* const word = reinterpret_cast<volatile LONG*>(&m_flags);
	LONG old = *word;
	for (;;)
	{
		const LONG seen = InterlockedCompareExchange(word, static_cast<LONG>((static_cast<unsigned int>(old) & ~clear) | set), old);
		if (seen == old)
		{
			return;
		}
		old = seen;
	}
}

// a window node from its creation parameters (named, its camera or the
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
	node->m_bClearDepth = params.m_clearDepth;
	node->m_bClearStencil = params.m_clearStencil;
	node->m_backgroundColour = params.m_backgroundColour;
	node->m_bRenderDeferred = params.m_deferred;
	node->m_bEnableRenderDebug = params.m_enableRenderDebug;
	node->m_bRenderUnkeyedPrims = params.m_renderUnkeyedPrims;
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
		const float x = static_cast<float>(target != 0 ? target->m_width : 1280u) / g_MouseRangeX;
		const float y = static_cast<float>(target != 0 ? target->m_height : 720u) / g_MouseRangeY;
		float scale = x / y;
		scale = static_cast<float>(scale / static_cast<double>(16.0f / 9.0f));
		const float scaled = scale * 1000.0f;
		const float offset = (1000.0f - scaled) * 0.5f;
		const float height = params.m_rect.m_height * scale;
		const float top = scale * params.m_rect.m_top + offset;
		if ((params.m_renderMask & SlSceneLayer_View0) != 0 && (params.m_rect.m_top != top || params.m_rect.m_height != height))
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

// the "DefaultWindow" (the app's default window colour, black without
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

// A window leaving rendering hands its task lists to the render thread. The task does nothing.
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

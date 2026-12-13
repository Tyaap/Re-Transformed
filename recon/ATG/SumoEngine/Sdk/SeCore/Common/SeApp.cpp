
#include <intrin.h>
#include <stdio.h>
#include <share.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <DbgHelp.h>
#include "SeApp.h"
#include "SeRTTI.h"
#include "SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlDisplayCapture.h"
#include "SlRender/PcDx9/SlFrameProfile.h"

// SlModel.cpp's check of the parallel skinning (SART_SKINCHECK)
extern unsigned int g_SlModel_skinChecked;
extern unsigned int g_SlModel_skinMismatched;
#include "SeNodeBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeManagerBaseTypes.h"
#include "SeManagedNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlRender/Common/SlRendererInitCommand.h"
#include "SeLimbo.h"
#include <new>
#include "SePtr.h"
#include "SeMessageManager.h"
#include "SeMemoryManager.h"
#include "SeClockManager.h"
#include "SeFrameScheduler.h"
#include "SeTickRate.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SeNodeRelease.h"
#include "SlFile/Common/SlFile.h"
#include <map>
#include "SeAppNameLess.h"
#include "SlFile/Common/SlFileBanks.h"
#include "SlFile/Common/SlFileSystemDefault.h"
#include "SlFile/Common/SlFileProjectConfigLoader.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "SeGlobalNodeStateDirtyFlags_v2.h"
#include "SeBuildStamp.h"
#include "SeInterpolation.h"
#include "SlCore/Common/SlPreciseWait.h"

#pragma warning(disable : 4355)   // 'this' in a member initializer list (the constructors below)

namespace
{
	const char* const kRule = "-----------------------------------------------------------------------------------------------------------------------------------------------\n";

	const char* const kRule2 = "-----------------------------------------------------------------------------------------------------------------------------------------------\n";

	const char* const kRuleStars = "*********************************************************************************************\n";

	const char* const kRule4 = "-----------------------------------------------------------------------------------------------------------------------------------------------\n";
}

unsigned int g_SeApp_GameStopTimeout = 10000;  // 0x00AF0054 (game stop attempts)

// Not in the original: the managers' updates run (UpdateManagers), for the limbo. The original advances the limbo once
// a frame, each frame one update: a released node is destroyed two advances later, after the window manager's update
// has cleaned it out of the scene graph cache. Uncapped, a frame may only render: the limbo advances only after a frame
// that updated, or a node could be destroyed while its cache line still points at it. It also waits for that update's
// synchronised update, which the original always ran first: the tick-group loop may hold a 60 Hz tick's frame (and so
// its synchronised update) to a later pass, and until then the particle manager still counts its threads as active
// (SlParticle::ms_ParticleThreadsActive), so a particle emitter scheduled for deletion is handed back to the manager
// again (SeInstanceParticleEmitterNode::RemoveFromGraph) on every pass. With the render thread blocked in a vsynced
// present, the frame was held on nearly every pass and a file with emitters could never be deleted: the loading
// screen waited on the limbo for ever.
unsigned int g_SeApp_managerUpdates = 0;
unsigned int g_SeApp_syncedUpdates = 0;  // g_SeApp_managerUpdates at the last synchronised update
unsigned int g_SeApp_limboUpdates = 0;
extern unsigned int g_SlRenderer_ringWaits;     // SlRenderer.cpp (self-test log)
extern __int64 g_SlRenderer_ringWaitTicks;
extern const char* g_SeApp_BuildDate = SE_BUILD_DATE("Jan 15 2014");  // 0x00AF00A0 ("Jan 15 2014")
extern const char* g_SeApp_BuildTime = SE_BUILD_TIME("10:36:12");  // 0x00AF00A4 ("10:36:12")
extern const char* g_SeApp_BuildType = "Release.Final";  // 0x00AF00A8 ("Release.Final")

int g_SeEngine_Release;  // 0x00BC3EF4
float g_SeEngine_ArchitectureVersion;  // 0x00BC3EF8

SeApp* SeApp::ms_pSingleton;  // 0x00BC3E28

// the manager of that name (case ignored; an unnamed one is "NoName"), or none
SeManagerBase* SeApp::FindManager(const char* name)
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		const char* managerName = manager->GetName();
		if (_stricmp(name, managerName) == 0)
		{
			return manager;
		}
	}
	return 0;
}

// the manager with an RTTI block of that class id, or none
SeManagerBase* SeApp::FindManager(unsigned int classId)
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		SE_RTTI* const* const blocks = manager->m_rttiBlocks.m_ppItems;
		for (unsigned int i = 0; i < manager->m_rttiBlocks.GetSize(); ++i)
		{
			if (blocks[i]->m_classId == classId)
			{
				return manager;
			}
		}
	}
	return 0;
}

void* SeMessageManager::AllocMessage(unsigned int size, unsigned int extra)
{
	if (SeMessageManager::ms_pSE_RTTI_SINGLETON == 0 || (SeMessageManager::ms_pSE_RTTI_SINGLETON->m_openFlags & 0x40) == 0)
	{
		return 0;
	}
	if (size == 0)
	{
		size = 124;
	}
	const unsigned int total = size + extra;
	SlHeapBasicSingle* const heap = m_pHeap;
	const SlMutex& lock = heap->m_mutex;
	lock.Lock();
	void* const memory = heap->AlignLow(total, 16);
	lock.Unlock();
	SlDebugHeap<SlMutex>* const debugHeap = heap->m_pDebugHeap;
	if (debugHeap != 0)
	{
		debugHeap->AddAllocation(memory, total, heap->m_bTrack);
	}
	if (memory != 0)
	{
		memset(memory, 0, total);
		SeMessageBase* const message = static_cast<SeMessageBase*>(memory);
		message->m_flags |= 2;
		message->m_allocSize = size;
	}
	return memory;
}

// the head of the manager list.
SeManagerBase* SeApp::GetFirstManager() const
{
	return m_pManagers;
}

// the manager list put in priority order, lowest first; managers of equal priority keep
// their order (each one goes in before the first with a higher priority)
void SeApp::SortManagers()
{
	SeManagerBase* sorted = 0;
	SeManagerBase* next = m_pManagers;
	while (next != 0)
	{
		SeManagerBase* const manager = next;
		next = manager->m_pNextManager;
		manager->m_pNextManager = 0;
		if (sorted == 0)
		{
			sorted = manager;
			continue;
		}
		SeManagerBase* previous = 0;
		SeManagerBase* at = sorted;
		do
		{
			if (at->m_iPriority > manager->m_iPriority)
			{
				break;
			}
			previous = at;
			at = at->m_pNextManager;
		} while (at != 0);
		if (at == 0)
		{
			previous->m_pNextManager = manager;
			manager->m_pNextManager = at;
		}
		else if (previous == 0)
		{
			manager->m_pNextManager = sorted;
			sorted = manager;
		}
		else
		{
			manager->m_pNextManager = previous->m_pNextManager;
			previous->m_pNextManager = manager;
		}
	}
	m_pManagers = sorted;
}

// the order of the RTTI category map: no string first, then strcmp order
bool SeAppNameLess::operator()(const char* a, const char* b) const
{
	if (a == 0)
	{
		return a < b;
	}
	if (b == 0)
	{
		return false;
	}
	return strcmp(a, b) < 0;
}

// Starting and stopping the game: every manager, then the application itself, is told (OnGameStart and
// OnGameStop, returning their result flags); the results are combined.
SeOnGameResult SeApp::GameStart(unsigned int type)
{
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		const SeOnGameResult managerResult = manager->OnGameStart(type);
		if (managerResult.m_flags != 0)
		{
			result.m_flags |= managerResult.m_flags;
		}
	}
	const SeOnGameResult own = OnGameStart(type);
	if (own.m_flags != 0)
	{
		result.m_flags |= own.m_flags;
	}
	return result;
}

SeOnGameResult SeApp::GameStop(unsigned int type)
{
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		const SeOnGameResult managerResult = manager->OnGameStop(type);
		if (managerResult.m_flags != 0)
		{
			result.m_flags |= managerResult.m_flags;
		}
	}
	const SeOnGameResult own = OnGameStop(type);
	if (own.m_flags != 0)
	{
		result.m_flags |= own.m_flags;
	}
	return result;
}

// ExecuteStart, then ExecuteTick while it asks for more, then ExecuteFinish unless the state is SeAppState_Quit
int SeApp::Execute()
{
	if (ExecuteStart() == 0)
	{
		return 0;
	}
	while (ExecuteTick() != 0)
	{
	}
	if (static_cast<int>(m_state) != SeAppState_Quit)
	{
		ExecuteFinish();
	}
	return 1;
}

// the suspended state waits on the resume event through a three-state gate word (0 open, 1 signalled, 2 waiting);
// the resumed state signals the thread waiting on it
void SeApp::SetAppState(unsigned int state)
{
	if (state == SeAppState_Suspended)
	{
		m_previousState = m_state;
		m_state = SeAppState_Suspended;
		SlEventSlow* const event = &m_resumeEvent;
		volatile LONG* const gate = &event->m_state;
		if (InterlockedExchange(gate, 2) != 0)
		{
			InterlockedCompareExchange(gate, 0, 2);
			return;
		}
		if (WaitForSingleObject(event->m_hEvent, INFINITE) == WAIT_OBJECT_0
			&& InterlockedCompareExchange(gate, 0, 1) != 1
			&& WaitForSingleObject(event->m_hEvent, INFINITE) == WAIT_OBJECT_0)
		{
			InterlockedCompareExchange(gate, 0, 1);
		}
	}
	else
	{
		m_previousState = m_state;
		m_state = state;
		if (m_state == SeAppState_Resumed)
		{
			m_resumeEvent.Signal();
		}
	}
}

// every manager may veto the end of the update loop (OnTerminate)
unsigned int SeApp::OnTerminateUpdate()
{
	unsigned int done = 1;
	for (SeManagerBase* manager = ms_pSingleton->m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		done &= static_cast<unsigned int>(manager->OnTerminate());
	}
	return done;
}

void SeApp::AddToLimbo(SeNodeBase* node)
{
	m_limbo.AddNode(node);
}

// whether the limbo still holds nodes (ExecuteTick dumps the leaks once it is empty)
int SeApp::LimboHasNodes() const
{
	return m_limbo.m_waiting[0].GetSize() != 0 || m_limbo.m_waiting[1].GetSize() != 0 || m_limbo.m_waiting[2].GetSize() != 0 || m_limbo.m_busy.GetSize() != 0;
}

// Not in the original game: the cost of each manager's callbacks, for Plan C's CPU budget (the fast group's share
// of an update). On when SART_FRAMETIME_LOG is set; counted from the start of racing and written to the self-test
// log at the end ("# profile ...", SeSelfTest_Close).
namespace
{
	enum SeManagerProfilePhase
	{
		SeManagerProfile_PreUpdate,
		SeManagerProfile_Update,
		SeManagerProfile_PostUpdate,
		SeManagerProfile_SyncUpdate,
		SeManagerProfile_Render,
		SeManagerProfile_AppUpdate,
		SeManagerProfile_Clock,
		SeManagerProfile_Phases
	};

	struct SeManagerProfileEntry
	{
		const void* m_key;
		unsigned int m_phase;
		const char* m_name;
		__int64 m_total;
		__int64 m_max;
		unsigned int m_calls;
	};

	SeManagerProfileEntry g_SeApp_ManagerProfile[256];
	unsigned int g_SeApp_ManagerProfileCount;
	unsigned int g_SeApp_ManagerProfileUpdates;  // updates (RunSimulationTick) counted
	unsigned int g_SeApp_ManagerProfileFrames;  // frames rendered counted
	__int64 g_SeApp_CappedSyncTicks;  // the capped loop's synchronised update and clock, this frame

	void SeManagerProfile_Add(const void* key, unsigned int phase, const char* name, __int64 ticks)
	{
		SeManagerProfileEntry* entry = 0;
		for (unsigned int i = 0; i < g_SeApp_ManagerProfileCount; ++i)
		{
			if (g_SeApp_ManagerProfile[i].m_key == key && g_SeApp_ManagerProfile[i].m_phase == phase)
			{
				entry = &g_SeApp_ManagerProfile[i];
				break;
			}
		}
		if (entry == 0)
		{
			if (g_SeApp_ManagerProfileCount >= sizeof(g_SeApp_ManagerProfile) / sizeof(g_SeApp_ManagerProfile[0]))
			{
				return;
			}
			entry = &g_SeApp_ManagerProfile[g_SeApp_ManagerProfileCount++];
			entry->m_key = key;
			entry->m_phase = phase;
			entry->m_name = name != 0 ? name : "?";
			entry->m_total = entry->m_max = 0;
			entry->m_calls = 0;
		}
		entry->m_total += ticks;
		if (ticks > entry->m_max)
		{
			entry->m_max = ticks;
		}
		++entry->m_calls;
	}

	const char* SeManagerProfile_Name(const SeManagerBase* manager)
	{
		const SE_RTTI* const rtti = manager->GetSE_RTTI();
		return rtti != 0 ? rtti->m_pName : "?";
	}

	void SeManagerProfile_Reset()
	{
		g_SeApp_ManagerProfileCount = 0;
		g_SeApp_ManagerProfileUpdates = 0;
		g_SeApp_ManagerProfileFrames = 0;
	}
}

// a manager callback, timed when profiling (without any wait for the render thread inside it)
#define SE_APP_PROFILED_CALL(phase, manager, call) \
	if (SlFrameProfile_Active() != 0) \
	{ \
		const __int64 profileWait = SlFrameProfile_SyncWaitThisFrame(); \
		const __int64 profileStart = SlFrameProfile_Now(); \
		manager->call(); \
		SeManagerProfile_Add(manager, phase, SeManagerProfile_Name(manager), \
			SlFrameProfile_Now() - profileStart - (SlFrameProfile_SyncWaitThisFrame() - profileWait)); \
	} \
	else \
	{ \
		manager->call(); \
	}

// the open (0x1), active (0x4) managers that asked for the update callback, not suspended
// (0x20) or held (0x2000), updated
void SeApp::UpdateManagers()
{
	++g_SeApp_managerUpdates;
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_callbacks[1].m_count, 0)); ++i)
	{
		SeManagerBase* const manager = m_callbacks[1].m_ppManagers[i];
		const unsigned int flags = manager->m_nodeFlags;
		if ((flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) &&
			(flags & SeNodeBaseFlag_DisableThisUpdate) == 0 && (flags & SeNodeBaseFlag_NoUpdateCallback) == 0)
		{
			SE_APP_PROFILED_CALL(SeManagerProfile_Update, manager, OnUpdate)
		}
	}
}

// as UpdateManagers, the pre-update callback
void SeApp::PreUpdateManagers()
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_callbacks[0].m_count, 0)); ++i)
	{
		SeManagerBase* const manager = m_callbacks[0].m_ppManagers[i];
		const unsigned int flags = manager->m_nodeFlags;
		if ((flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) &&
			(flags & SeNodeBaseFlag_DisableThisUpdate) == 0 && (flags & SeNodeBaseFlag_NoUpdateCallback) == 0)
		{
			SE_APP_PROFILED_CALL(SeManagerProfile_PreUpdate, manager, OnPreUpdate)
		}
	}
}

// as UpdateManagers, the post-update callback
void SeApp::PostUpdateManagers()
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_callbacks[2].m_count, 0)); ++i)
	{
		SeManagerBase* const manager = m_callbacks[2].m_ppManagers[i];
		const unsigned int flags = manager->m_nodeFlags;
		if ((flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) &&
			(flags & SeNodeBaseFlag_DisableThisUpdate) == 0 && (flags & SeNodeBaseFlag_NoUpdateCallback) == 0)
		{
			SE_APP_PROFILED_CALL(SeManagerProfile_PostUpdate, manager, OnPostUpdate)
		}
	}
}

// the open (0x1), visible (0x2) managers that asked for the render callback, rendered
void SeApp::RenderManagers()
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_callbacks[4].m_count, 0)); ++i)
	{
		SeManagerBase* const manager = m_callbacks[4].m_ppManagers[i];
		if ((manager->m_nodeFlags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender))
		{
			SE_APP_PROFILED_CALL(SeManagerProfile_Render, manager, OnRender)
		}
	}
}

// lower case, the usual extended ASCII punctuation turned into plain ASCII and any other character
// outside ' '..'~' replaced by '_'; returns how many characters were changed (the slashes turned
// round are not counted)
int SeApp::ASCIISanitiseString(SlStringT<char>& string)
{
	string.SetToLower();
	string.Replace('\\', '/');
	int changed = string.Replace('\x82', ',');
	changed += string.Replace('\x91', '\'');
	changed += string.Replace('\x92', '\'');
	changed += string.Replace('\x93', '"');
	changed += string.Replace('\x94', '"');
	changed += string.Replace('\x96', '-');
	changed += string.Replace('\x97', '-');
	changed += string.Replace('\xAD', '-');
	for (unsigned int i = 0; i < string.m_uLength; ++i)
	{
		// past the end the character reads as 0
		const char c = i < string.m_uLength ? string.m_pData[i] : 0;
		if (c < ' ' || c > '~')
		{
			string.m_pData[i] = '_';
			++changed;
		}
	}
	return changed;
}

// whether a class derives from another: its bit in the derivation matrix (a row per base RTTI index)
int SeApp::RTTIDerivesFrom(const SE_RTTI& derived, const SE_RTTI& base)
{
	const int bit = base.m_index * m_rttiByIndex.GetSize() + derived.m_index;
	return (m_derivationBits[bit >> 3] & (1 << (bit & 7))) != 0;
}

// the active (0x1 | 0x4) managers that asked for the synchronised update callback and are not
// excluded from it (0x800), given it
void SeApp::OnSynchronisedUpdate()
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_callbacks[5].m_count, 0)); ++i)
	{
		SeManagerBase* const manager = m_callbacks[5].m_ppManagers[i];
		const unsigned int flags = manager->m_nodeFlags;
		if ((flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) && (flags & SeNodeBaseFlag_Suspended) == 0)
		{
			SE_APP_PROFILED_CALL(SeManagerProfile_SyncUpdate, manager, OnSynchronisedUpdate)
		}
	}
	g_SeApp_syncedUpdates = g_SeApp_managerUpdates;
}

// every manager on the list released and the storage freed, leaving the list empty
inline void SeManagerCallbackList::ReleaseAll()
{
	const unsigned int count = static_cast<unsigned int>(InterlockedExchangeAdd(&m_count, 0));
	InterlockedExchange(&m_count, 0);
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_ppManagers[i] != 0)
		{
			m_ppManagers[i]->Release();
			m_ppManagers[i] = 0;
		}
	}
	if (m_ppManagers != 0)
	{
		delete[] m_ppManagers;
	}
	m_ppManagers = 0;
	InterlockedExchange(&m_capacity, 0);
}

// an empty list: no storage, count and capacity zero
SeManagerCallbackList::SeManagerCallbackList()
{
	InterlockedExchange(&m_count, 0);
	InterlockedExchange(&m_capacity, 0);
	m_ppManagers = 0;
	InterlockedExchange(&m_count, 0);
	InterlockedExchange(&m_capacity, 0);
}

// the node of that class id, made by its SE_RTTI's create function, named (or left
// unnamed), created (OnCreate, OnCreateObjects), registered with its owner, registered as a node
// when asked and marked in the dirty node bits when its flags have bit 0x8000; none (reported)
// when the manager has no such class
SeNodeBase* SeManagerBase::CreateNode(unsigned int classId, unsigned int registerNode, const char* name)
{
	for (unsigned int i = 0; i < m_rttiBlocks.GetSize(); ++i)
	{
		SE_RTTI* const rtti = m_rttiBlocks[i];
		if (rtti->m_classId != classId)
		{
			continue;
		}
		SeNodeBase* const node = static_cast<SeNodeBase*>(m_rttiBlocks[i]->m_pCreate());
		if (name != 0)
		{
			node->SetUidName(name, 0);
		}
		else
		{
			node->SetNameInternal(0);
		}
		node->OnCreate();
		node->OnCreateObjects();
		node->RegisterWithOwner();
		if (registerNode != 0)
		{
			node->RegisterNode();
		}
		if ((node->m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
		{
			SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[node->m_cacheIndex >> 5] |= 1u << (node->m_cacheIndex & 0x1F);
		}
		return node;
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoEngine\\Sdk\\SeCore\\PcDx9\\PropertySheets\\..\\..\\..\\SeCore/Common/SeManagerBase.h", 327);
	SlDebugPrintf(SlDebugLevel_Error, "CreateObject: Class hash Id :%d Could not be found, object was not created", classId);
	return 0;
}

// Initialises every class of one object type (1 managers, 0 nodes, negative all) not yet
// initialised; classes registered twice under one name share the first's. Each manager class's
// singleton joins the manager list. The sizes are logged.
void SeApp::InitialiseRTTIObjects(int type)
{
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel(" SumoEngine... Initialising RTTI Objects: %s...\n", type == 1 ? "Managers" : "Nodes");
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SeSceneGraphCache_v2::ms_tDirtyFlags.Initialise();
	int count = 0;
	unsigned int bytes = 0;
	for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
	{
		if ((type >= 0 && rtti->GetObjectType() != type) || rtti->IsInitialised() != 0)
		{
			continue;
		}
		rtti->Init(0);
		if (rtti->GetObjectType() == 1)
		{
			SeManagerBase* const manager = rtti->m_ppManager != 0 ? (*rtti->m_ppManager != 0 ? *rtti->m_ppManager : 0) : 0;
			manager->m_pNextManager = m_pManagers;
			m_pManagers = manager;
		}
		const char* const name = rtti->m_pName;
		for (SE_RTTI* other = rtti->GetNextRTTI(); other != 0; other = other->GetNextRTTI())
		{
			if (strcmp(name, other->m_pName) == 0)
			{
				other->Init(rtti);
				other->m_isDuplicateName = 1;
			}
		}
		SlStringT<char> text;
		SlStringT<char> size;
		text.Sprintf("Initialising Object: %s", rtti->m_pName);
		size.Sprintf(" | Size:%d Kb (%d) bytes | Align (16): %d remainder \n", rtti->m_size >> 10, rtti->m_size, rtti->m_size & 0xF);
		text += size;
		SlDebugPrintfNoLevel(text.AsChar());
		++count;
		bytes += rtti->m_size;
	}
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel(" SumoEngine... Initialised %d Rtti Objects taking %d Kb (%d) bytes\n", count, bytes >> 10, bytes);
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
}

SePtr<SeNodeBase> SeApp::FindNodeByName(const char* name, unsigned int definitions, unsigned int instances)
{
	SeManagerBase* manager = m_pManagers;
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = name; *c != 0; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	for (; manager != 0; manager = manager->m_pNextManager)
	{
		const SePtr<SeNodeBase> held(manager->FindNodeByName(hash, definitions, instances).Get());
		SeNodeBase* const node = held.Get();
		if (node != 0)
		{
			const char* const nodeName = node->GetName();
			if (strcmp(nodeName, name) == 0)
			{
				return SePtr<SeNodeBase>(node);
			}
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 210);
			SlDebugPrintf(SlDebugLevel_Warning, "Hash Collision '%s' '%s'", node->GetName(), name);
		}
	}
	return SePtr<SeNodeBase>();
}

// FindNodeByName in one manager: the manager of that name looked up, then its node of the name's
// hash; no hash collision check here.
SePtr<SeNodeBase> SeApp::FindNodeByName(const char* managerName, const char* name, unsigned int definitions, unsigned int instances)
{
	SeManagerBase* const manager = FindManager(managerName);
	if (manager == 0)
	{
		return SePtr<SeNodeBase>();
	}
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = name; *c != 0; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	return manager->FindNodeByName(hash, definitions, instances);
}

// the command line taken, with extended ASCII characters replaced (and reported)
void SeApp::SetCommandLine(const char* commandLine)
{
	SlStringT<char> text(commandLine);
	const int replaced = SeApp::ASCIISanitiseString(text);
	if (replaced != 0)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "=====================================");
		SlDebugPrintf(SlDebugLevel_Warning, "Extended ASCII Characters found in Command Line, replaced or converted %i characters. Check Command Line:", replaced);
		SlDebugPrintf(SlDebugLevel_Warning, "Original:\"%s\"", commandLine);
		SlDebugPrintf(SlDebugLevel_Warning, "Modified:\"%s\"", text.AsChar());
		SlDebugPrintf(SlDebugLevel_Warning, "=====================================");
	}
	m_commandLine = text.AsChar();
}

// the argument of that name (case ignored), or none
const SeAppCmdLineArg* SeApp::FindCommandLineArg(const char* name) const
{
	for (unsigned int i = 0; i < m_args.GetSize(); ++i)
	{
		if (m_args[i].m_name.CompareCaseInsensitive(name))
		{
			return &m_args[i];
		}
	}
	return 0;
}

void SeApp::AddCallback(SeManagerBase* manager, int kind)
{
	SeManagerCallbackList& list = m_callbacks[kind];
	long* const count = &list.m_count;
	long* const capacity = &list.m_capacity;
	SeManagerBase**& data = list.m_ppManagers;
	if (InterlockedExchangeAdd(count, 0) == InterlockedExchangeAdd(capacity, 0))
	{
		unsigned int grown;
		if (InterlockedExchangeAdd(capacity, 0) == 0)
		{
			grown = 4;
		}
		else
		{
			const long current = InterlockedExchangeAdd(capacity, 0);
			grown = static_cast<unsigned int>(InterlockedExchangeAdd(capacity, 0) / 2 + current);
		}
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		SeManagerBase** const array = static_cast<SeManagerBase**>(g_pGlobalAllocator->Alloc(grown * 4, 16, 1, 0));
		memcpy(array, data, InterlockedExchangeAdd(count, 0) * 4);
		if (data != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(data, 1);
		}
		data = array;
		InterlockedExchange(capacity, static_cast<long>(grown));
	}
	const long index = InterlockedIncrement(count);
	data[index - 1] = manager;
	if (manager != 0)
	{
		manager->m_refCount.Increment();
	}
	InterlockedExchangeAdd(count, 0);
}

// the node of that class id held, or none (reported with the manager's class name)
SePtr<SeNodeBase> SeManagerBase::CreateObject(unsigned int classId, unsigned int registerNode, const char* name)
{
	SeNodeBase* const object = CreateNode(classId, registerNode, name);
	if (object != 0)
	{
		return SePtr<SeNodeBase>(object);
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoEngine\\Sdk\\SeCore\\PcDx9\\PropertySheets\\..\\..\\..\\SeCore/Common/SeManagerBase.h", 234);
	SlDebugPrintf(SlDebugLevel_Warning, "SeApp::CreateObject Unable to create an object of type <0x%x> ( class type hash id does not belong to this factory (%s)).", classId, GetClassName());
	return SePtr<SeNodeBase>();
}

// the first manager that knows the uid -- as a definition (FindDefinition(unsigned int))
// when asked, then as an instance (FindInstance(unsigned int)) when asked.
SePtr<SeNodeBase> SeApp::FindNodeByUid(unsigned int uid, unsigned int definitions, unsigned int instances)
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		if (definitions != 0)
		{
			const SePtr<SeNodeBase> node = manager->FindDefinition(uid);
			if (node.Get() != 0)
			{
				return node;
			}
		}
		if (instances != 0)
		{
			const SePtr<SeNodeBase> node = manager->FindInstance(uid);
			if (node.Get() != 0)
			{
				return node;
			}
		}
	}
	return SePtr<SeNodeBase>();
}

SePtr<SeNodeBase> SeApp::CreateObject(const SlStringT<char>& type, unsigned int first, const char* second)
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		for (unsigned int i = 0; i < manager->m_rttiBlocks.GetSize(); ++i)
		{
			SE_RTTI* const rtti = manager->m_rttiBlocks[i];
			if (rtti->m_classId != const_cast<SlStringT<char>& >(type).GetHash())
			{
				continue;
			}
			SeManagerBase** const factory = rtti->m_ppManager;
			if (factory != 0 && *factory != 0)
			{
				const SePtr<SeNodeBase> created = (*factory)->CreateObject(rtti->m_classId, first, second);
				return created;
			}
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 441);
			SlDebugPrintf(SlDebugLevel_Warning, "SeApp::CreateObject Unable to create an object of type <%s> ( found object type but no manager for this object was registered ).",
				type.AsChar());
			return SePtr<SeNodeBase>();
		}
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 451);
	SlDebugPrintf(SlDebugLevel_Warning, "SeApp::CreateObject Unable to create an object of type <%s> ( manager for this object could not be found ).",
		type.AsChar());
	return SePtr<SeNodeBase>();
}

// the managers shut down last to first, in stages: the resource handlers dropped, two close
// passes, each manager's runtime data deleted, a final pass, the files and callback lists
// released, each manager closed, then the RTTI objects and the remaining application storage
int SeApp::CloseManagers()
{
	m_limbo.Empty(-1);
	for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
	{
		rtti->UnregisterSlResourceNodeHandler();
	}
	Se_TPointerArray<SeManagerBase> managers;
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		managers.Add(manager);
	}
	for (int pass = 0; pass < 2; ++pass)
	{
		for (int i = static_cast<int>(managers.GetSize()) - 1; i >= 0; --i)
		{
			managers[i]->OnRendererFlush(pass);
		}
	}
	for (int i = static_cast<int>(managers.GetSize()) - 1; i >= 0; --i)
	{
		SlStringT<char> text;
		text.Sprintf("Deleting Runtime Manager Data: %s...", managers[i]->GetName());
		SlDebugPrintfNoLevel(text.AsChar());
		managers[i]->OnDeleteObjects();
		m_limbo.Empty(-1);
		SlDebugPrintfNoLevel("\tOk.\n");
	}
	for (int i = static_cast<int>(managers.GetSize()) - 1; i >= 0; --i)
	{
		managers[i]->OnRendererFlush(SeManagerBase::kRendererFlush_Deleted);
	}
	SlFile::Shutdown();
	m_limbo.Empty(-1);
	for (int list = 0; list < 6; ++list)
	{
		m_callbacks[list].ReleaseAll();
	}
	for (int i = static_cast<int>(managers.GetSize()) - 1; i >= 0; --i)
	{
		const SlStringT<char> name(managers[i]->GetName());
		SlStringT<char> text;
		text.Sprintf("Closing Manager: %s...", managers[i]->GetName());
		SlDebugPrintfNoLevel(text.AsChar());
		managers[i]->OnClose();
		managers[i]->::SeManagerBase::OnClose();
		m_limbo.Empty(-1);
		SlDebugPrintfNoLevel("\tOk.\n", name.AsChar());
	}
	SE_RTTI::Shutdown();
	m_limbo.Empty(-1);
	for (int i = static_cast<int>(managers.GetSize()) - 1; i >= 0; --i)
	{
		managers[i]->GetSE_RTTIPtr()->Close();
	}
	m_limbo.Empty(-1);
	delete[] m_derivationBits;
	m_derivationBits = 0;
	m_limbo.Close();
	SeMemoryManager::Report();
	m_rttiByIndex.FreeStorage();
	return 1;
}

// the managers closed, then the platform
void SeApp::AppFinish()
{
	SlDebugPrintfNoLevel(kRule);
	SlDebugPrintfNoLevel(" Closing Managers...\n");
	SlDebugPrintfNoLevel(kRule);
	CloseManagers();
	SlDebugPrintfNoLevel(kRule);
	SlDebugPrintfNoLevel(" Closed Managers... Ok\n");
	SlDebugPrintfNoLevel(kRule);
	SlDebugPrintfNoLevel(kRule);
	SlDebugPrintfNoLevel(" Closing Platform...\n");
	SlDebugPrintfNoLevel(kRule);
	ClosePlatform();
	SlDebugPrintfNoLevel(kRule);
	SlDebugPrintfNoLevel(" Closed Platform... Ok\n");
	SlDebugPrintfNoLevel(kRule);
}

// an argument without values
SeAppCmdLineArg::SeAppCmdLineArg(const char* name) : m_name(name)
{
}

// a copy: the name and every value copied into storage of its own
SeAppCmdLineArg::SeAppCmdLineArg(const SeAppCmdLineArg& other) : m_name(other.m_name), m_values(other.m_values)
{
}

// the values destroyed and their storage given back, then the name
SeAppCmdLineArg::~SeAppCmdLineArg()
{
}

// every manager on the list released, then the storage freed
SeManagerCallbackList::~SeManagerCallbackList()
{
	ReleaseAll();
}

int SeApp::OnManagerOpenFailure(SeManagerBase*)
{
	return 0;
}

SePtr<SeNodeBase> SeApp::FindNodeByTag(const char* tag, unsigned int definitions, unsigned int instances) const
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		if (definitions != 0)
		{
			manager->m_definitionLock.Lock();
			++manager->m_definitionWalks;
			for (SeManagedNodeMap::const_iterator node = manager->m_pDefinitions->begin(); node != manager->m_pDefinitions->end(); ++node)
			{
				SeManagedNode* const found = node->second;
				const char* name = found->m_pTag;
				if (name == 0)
				{
					name = "NoTag";
				}
				if (_stricmp(name, tag) == 0)
				{
					--manager->m_definitionWalks;
					manager->m_definitionLock.Unlock();
					return SePtr<SeNodeBase>(found);
				}
			}
			--manager->m_definitionWalks;
			manager->m_definitionLock.Unlock();
		}
		if (instances != 0)
		{
			manager->m_instanceLock.Lock();
			++manager->m_instanceWalks;
			for (SeManagedNodeMap::const_iterator node = manager->m_pInstances->begin(); node != manager->m_pInstances->end(); ++node)
			{
				SeManagedNode* const found = node->second;
				const char* name = found->m_pTag;
				if (name == 0)
				{
					name = "NoTag";
				}
				if (_stricmp(name, tag) == 0)
				{
					--manager->m_instanceWalks;
					manager->m_instanceLock.Unlock();
					return SePtr<SeNodeBase>(found);
				}
			}
			--manager->m_instanceWalks;
			manager->m_instanceLock.Unlock();
		}
	}
	return SePtr<SeNodeBase>();
}

// the app's node list (m_nodeList) is refilled with the definitions and instances of every manager, each read under its lock.
void SeApp::CollectAllNodes()
{
	m_nodeList.m_count = 0;
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		manager->m_definitionLock.Lock();
		++manager->m_definitionWalks;
		for (SeManagedNodeMap::const_iterator node = manager->m_pDefinitions->begin(); node != manager->m_pDefinitions->end(); ++node)
		{
			m_nodeList.Add(node->second);
		}
		--manager->m_definitionWalks;
		manager->m_definitionLock.Unlock();
		manager->m_instanceLock.Lock();
		++manager->m_instanceWalks;
		for (SeManagedNodeMap::const_iterator node = manager->m_pInstances->begin(); node != manager->m_pInstances->end(); ++node)
		{
			m_nodeList.Add(node->second);
		}
		--manager->m_instanceWalks;
		manager->m_instanceLock.Unlock();
	}
}

// every node of every manager (definitions, then instances) except those on the node list
void SeApp::CollectManagedNodes(Se_TPointerArray<SeNodeBase>* nodes)
{
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		manager->m_definitionLock.Lock();
		++manager->m_definitionWalks;
		for (SeManagedNodeMap::const_iterator node = manager->m_pDefinitions->begin(); node != manager->m_pDefinitions->end(); ++node)
		{
			SeManagedNode* const value = node->second;
			const unsigned int count = m_nodeList.GetSize();
			bool skip = false;
			if (count == 0 || m_nodeList.m_ppItems != 0)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					if (m_nodeList[i] == value)
					{
						skip = true;
						break;
					}
				}
			}
			if (!skip)
			{
				nodes->Add(value);
			}
		}
		--manager->m_definitionWalks;
		manager->m_definitionLock.Unlock();
		manager->m_instanceLock.Lock();
		++manager->m_instanceWalks;
		for (SeManagedNodeMap::const_iterator node = manager->m_pInstances->begin(); node != manager->m_pInstances->end(); ++node)
		{
			SeManagedNode* const value = node->second;
			const unsigned int count = m_nodeList.GetSize();
			bool skip = false;
			if (count == 0 || m_nodeList.m_ppItems != 0)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					if (m_nodeList[i] == value)
					{
						skip = true;
						break;
					}
				}
			}
			if (!skip)
			{
				nodes->Add(value);
			}
		}
		--manager->m_instanceWalks;
		manager->m_instanceLock.Unlock();
	}
}

// a value appended (the storage grows by the grow step when full)
void SeAppCmdLineArg::AddValue(const char* value)
{
	m_values.Add(SlStringT<char>(value));
}

// the nodes still held by the managers once the application has finished: each one is a leaked
// resource, listed with the definitions first, then the instances
void SeApp::DumpNodeWatermark()
{
	SlDebugPrintfNoLevel(kRuleStars);
	SlDebugPrintfNoLevel("Dumping Watermark for nodes. Any nodes reported are resources that are leaking !\t\t\t\t\n");
	SlDebugPrintfNoLevel(kRuleStars);
	Se_TPointerArray<SeNodeBase> nodes;
	CollectManagedNodes(&nodes);
	unsigned int definitions = 0;
	unsigned int instances = 0;
	for (unsigned int i = 0; i < nodes.GetSize(); ++i)
	{
		definitions += nodes[i]->DerivesFrom("SeDefinitionNode") != 0;
		instances += nodes[i]->DerivesFrom("SeInstanceNode") != 0;
	}
	if (definitions != 0)
	{
		SlDebugPrintfNoLevel(kRuleStars);
		SlDebugPrintfNoLevel(" Definitions : (%d) -\n", definitions);
		for (unsigned int i = 0; i < nodes.GetSize(); ++i)
		{
			if (nodes[i]->DerivesFrom("SeDefinitionNode") != 0)
			{
				SlDebugPrintfNoLevel("\t  node Address   :  0x%p\n", nodes[i]);
				SlDebugPrintfNoLevel("\t  node name      :  \"%s\"\n", nodes[i]->GetName());
				SlDebugPrintfNoLevel("\t  node class name:  \"%s\"\n", nodes[i]->GetSE_RTTI()->m_pName);
				SlDebugPrintfNoLevel("\t  node ref count : %d\n", nodes[i]->m_refCount.Get());
			}
		}
	}
	if (instances != 0)
	{
		SlDebugPrintfNoLevel(kRuleStars);
		SlDebugPrintfNoLevel(" Instances :(%d) -\n", instances);
		for (unsigned int i = 0; i < nodes.GetSize(); ++i)
		{
			if (nodes[i]->DerivesFrom("SeInstanceNode") != 0)
			{
				SlDebugPrintfNoLevel("\t  node Address   :  0x%p\n", nodes[i]);
				SlDebugPrintfNoLevel("\t  node name      :  \"%s\"\n", nodes[i]->GetName());
				SlDebugPrintfNoLevel("\t  node class name:  \"%s\"\n", nodes[i]->GetSE_RTTI()->m_pName);
				SlDebugPrintfNoLevel("\t  node ref count : %d\n", nodes[i]->m_refCount.Get());
			}
		}
	}
	SlDebugPrintfNoLevel(kRuleStars);
	SlDebugPrintfNoLevel("End of dump Report (Leaked Defs: %d Inst:%d)\n", definitions, instances);
	SlDebugPrintfNoLevel(kRuleStars);
}

void SePhysicsManager_Tick();
void SePhysicsManager_EndTicks();
void SePhysicsManager_OpenTicks();
unsigned int SePhysicsManager_TicksOpen();
unsigned int SePhysicsManager_HashBodies();
void SeWindowManager_RecordFastTick();
namespace
{
	void SeSelfTest_AfterUpdate();
}

void SeApp::RunSimulationTick()
{
	PreUpdateManagers();
	if (SeTickRate::g_tickGroups != 0)
	{
		// the tick groups outside their loop (closing): the update's steps at once
		const unsigned int frameSteps = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameSteps;
		const unsigned int steps = (frameSteps != 0xFFFFFFFFu ? frameSteps : 1u) * SeTickRate::TicksPerBaseTick();
		for (unsigned int i = 0; i < steps; ++i)
		{
			const unsigned int perTick = SeTickRate::TicksPerBaseTick();
			// the step's place in its 60 Hz tick, counted back from the last (every perTick-th step ends a tick)
			SeTickRate::g_fastTick = perTick - 1 - (steps - 1 - i) % perTick;
			SePhysicsManager_Tick();
		}
		SePhysicsManager_EndTicks();
	}
	if (SlFrameProfile_Active() != 0)
	{
		const __int64 profileStart = SlFrameProfile_Now();
		OnUpdate();
		SeManagerProfile_Add(this, SeManagerProfile_AppUpdate, "SeApp::OnUpdate (the game)", SlFrameProfile_Now() - profileStart);
		++g_SeApp_ManagerProfileUpdates;
	}
	else
	{
		OnUpdate();
	}
	UpdateManagers();
	PostUpdateManagers();
	SeSelfTest_AfterUpdate();
}

void SeApp::RunFrameEnd()
{
	RenderManagers();
	const __int64 syncStart = SlFrameProfile_Now();
	OnSynchronisedUpdate();
	SeClockManager::ms_pSE_RTTI_SINGLETON->OnSynchronisedUpdateClock();
	g_SeApp_CappedSyncTicks = SlFrameProfile_Now() - syncStart;
}

// Not from the original game: paced ticks (docs/UncappedFrameRatePlanC_240Hz.docx 5.4). The uncapped loop starts
// each tick when it falls due, waiting for the render thread only until then; SART_PACED=0 goes back to burst mode
// (a tick waits for the frame that follows the render thread's).
namespace
{
	int g_SeApp_paced = -1;
	// the tick groups' loop (RunTickGroupFrame): the fast ticks run, the ones consumed from the timeline but not
	// yet run, the next fast tick's place in its 60 Hz tick (0 begins it), and the steps the open 60 Hz tick owes
	unsigned int g_SeApp_fastTicks;
	unsigned int g_SeApp_fastPending;
	unsigned int g_SeApp_fastPhase;
	unsigned int g_SeApp_stepsOwed;
	// slow first (rates above 60; SART_SLOWFIRST=0 turns it off): the 60 Hz tick (pre-update, its last step, update)
	// runs at the first fast tick of the 60 Hz period and the next tick's other steps run ahead of it, at the fast
	// ticks after it, so its frame (which the next pre-update must follow) may wait for the render thread while those
	// ticks run on time. The steps run ahead, and a 60 Hz tick's frame still to build
	unsigned int g_SeApp_stepsAhead;
	unsigned int g_SeApp_slowFramePending;
	int g_SeApp_slowFirst = -1;
	// self-test log: 60 Hz ticks held for their last tick's frame (slow first), the time waited for the render thread
	// then, and the longest synchronised update (the particles' wait for the render thread is in it), in QPC counts
	unsigned int g_SeApp_statMustBuild;
	__int64 g_SeApp_statMustWait;
	__int64 g_SeApp_statSyncMax;

	unsigned int SeApp_SlowFirst()
	{
		if (g_SeApp_slowFirst < 0)
		{
			char text[8];
			const DWORD length = GetEnvironmentVariableA("SART_SLOWFIRST", text, sizeof(text));
			g_SeApp_slowFirst = (length != 0 && length < sizeof(text) && text[0] == '0') ? 0 : 1;
		}
		return SeTickRate::TicksPerBaseTick() > 1 ? static_cast<unsigned int>(g_SeApp_slowFirst) : 0u;
	}
	// frames built only when done in time for the next tick (SART_FITBUILD=0: whenever the render thread is free)
	int g_SeApp_fitBuild = -1;
	unsigned int SeApp_FitBuild()
	{
		if (g_SeApp_fitBuild < 0)
		{
			char text[8];
			const DWORD length = GetEnvironmentVariableA("SART_FITBUILD", text, sizeof(text));
			g_SeApp_fitBuild = (length != 0 && length < sizeof(text) && text[0] == '0') ? 0 : 1;
		}
		return static_cast<unsigned int>(g_SeApp_fitBuild);
	}
	// the self-test's determinism check: a running hash of the physics bodies after each update, and the updates
	unsigned int g_SeApp_simHash = 2166136261u;
	unsigned int g_SeApp_simUpdates;

	unsigned int SeApp_Paced()
	{
		if (g_SeApp_paced < 0)
		{
			const char* const value = getenv("SART_PACED");
			g_SeApp_paced = value != 0 && value[0] == '0' ? 0 : 1;
		}
		return static_cast<unsigned int>(g_SeApp_paced);
	}
}

// Not in the original game: the self-test log for automated runs (tests\run_game_tests.bat). With SART_SELFTEST_LOG
// set to a file, one line a second: the frames drawn, those without an update, the updates, the clock's 60 Hz steps
// and simulated seconds, the longest frame, blended re-sends and the entities tracked for blending. With
// SART_SELFTEST_SECONDS the game also quits by itself after that long (as if its window were closed).
namespace
{
	struct SeSelfTest
	{
		unsigned int m_checked;
		FILE* m_pLog;
		double m_quitAfter;
		__int64 m_frequency;
		__int64 m_start;
		__int64 m_secondStart;
		__int64 m_lastFrame;
		unsigned int m_frames;
		unsigned int m_renderOnly;
		unsigned int m_updates;
		unsigned int m_steps;
		double m_simTime;
		double m_maxFrame;
		unsigned int m_blendSends;
		unsigned int m_quitting;
		unsigned int m_waitForRace;  // SART_SELFTEST_RACE: the seconds count from when the race is set up (countdown included)
		unsigned int m_raceSeen;  // the highest race state logged (SeTickRate::g_statRace)
		unsigned int m_respotsSeen;  // the respots logged (SeTickRate::g_statRespots)
		double m_timedFrom;  // when the timed part began (0, or the race start)
		// SART_CAPTURE: "seconds,seconds,..." after racing starts (after the timed start without a race), a burst of
		// SART_CAPTURE_FRAMES frames (default 60) each, into SART_CAPTURE_DIR\burst_N
		unsigned int m_capture;
		double m_captureAt[8];
		unsigned int m_captureMetres[8];  // the capture is at a race distance (m: 1), or seconds since the game started (s: 2), not a time after racing starts
		unsigned int m_captureCount;
		unsigned int m_captureNext;
		unsigned int m_captureFrames;
		char m_captureDir[MAX_PATH];
		double m_racingFrom;
		unsigned int m_stepCount;  // the clock's steps so far, for the frame tag
		// the uncapped loop's ticks this second: how late each started after it fell due
		unsigned int m_ticksTimed;
		unsigned int m_ticksOnTime;  // within 1 ms
		double m_tickLateSum;
		double m_tickLateMax;
	};
	SeSelfTest g_SeApp_SelfTest;

	// a crash during a self-test run: the exception and the stack, named from the PDB, go to the log ("# crash")
	typedef BOOL(WINAPI* SeSelfTest_SymInitializeFn)(HANDLE, PCSTR, BOOL);
	typedef DWORD(WINAPI* SeSelfTest_SymSetOptionsFn)(DWORD);
	typedef BOOL(WINAPI* SeSelfTest_StackWalk64Fn)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID, PREAD_PROCESS_MEMORY_ROUTINE64,
		PFUNCTION_TABLE_ACCESS_ROUTINE64, PGET_MODULE_BASE_ROUTINE64, PTRANSLATE_ADDRESS_ROUTINE64);
	typedef BOOL(WINAPI* SeSelfTest_SymFromAddrFn)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);
	typedef BOOL(WINAPI* SeSelfTest_SymGetLineFromAddr64Fn)(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64);

	LONG WINAPI SeSelfTest_CrashFilter(EXCEPTION_POINTERS* info)
	{
		FILE* const log = g_SeApp_SelfTest.m_pLog;
		if (log == 0)
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}
		const EXCEPTION_RECORD* const record = info->ExceptionRecord;
		fprintf(log, "# crash code=0x%08lX address=0x%p", record->ExceptionCode, record->ExceptionAddress);
		if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
		{
			fprintf(log, " %s 0x%p", record->ExceptionInformation[0] != 0 ? "writing" : "reading",
				reinterpret_cast<void*>(record->ExceptionInformation[1]));
		}
		fprintf(log, "\n");
		fflush(log);
		const HMODULE dbghelp = LoadLibraryA("dbghelp.dll");
		SeSelfTest_SymInitializeFn symInitialize = dbghelp != 0 ? reinterpret_cast<SeSelfTest_SymInitializeFn>(GetProcAddress(dbghelp, "SymInitialize")) : 0;
		SeSelfTest_SymSetOptionsFn symSetOptions = dbghelp != 0 ? reinterpret_cast<SeSelfTest_SymSetOptionsFn>(GetProcAddress(dbghelp, "SymSetOptions")) : 0;
		SeSelfTest_StackWalk64Fn stackWalk = dbghelp != 0 ? reinterpret_cast<SeSelfTest_StackWalk64Fn>(GetProcAddress(dbghelp, "StackWalk64")) : 0;
		SeSelfTest_SymFromAddrFn symFromAddr = dbghelp != 0 ? reinterpret_cast<SeSelfTest_SymFromAddrFn>(GetProcAddress(dbghelp, "SymFromAddr")) : 0;
		SeSelfTest_SymGetLineFromAddr64Fn symGetLine = dbghelp != 0 ? reinterpret_cast<SeSelfTest_SymGetLineFromAddr64Fn>(GetProcAddress(dbghelp, "SymGetLineFromAddr64")) : 0;
		PFUNCTION_TABLE_ACCESS_ROUTINE64 tableAccess = dbghelp != 0 ? reinterpret_cast<PFUNCTION_TABLE_ACCESS_ROUTINE64>(GetProcAddress(dbghelp, "SymFunctionTableAccess64")) : 0;
		PGET_MODULE_BASE_ROUTINE64 moduleBase = dbghelp != 0 ? reinterpret_cast<PGET_MODULE_BASE_ROUTINE64>(GetProcAddress(dbghelp, "SymGetModuleBase64")) : 0;
		if (symInitialize == 0 || stackWalk == 0 || symFromAddr == 0 || tableAccess == 0 || moduleBase == 0)
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}
		const HANDLE process = GetCurrentProcess();
		if (symSetOptions != 0)
		{
			symSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
		}
		// the PDB sits by the exe, not in the working folder (the game's)
		char searchPath[MAX_PATH];
		const DWORD pathLength = GetModuleFileNameA(0, searchPath, sizeof(searchPath));
		char* const slash = pathLength != 0 && pathLength < sizeof(searchPath) ? strrchr(searchPath, '\\') : 0;
		if (slash != 0)
		{
			*slash = 0;
		}
		symInitialize(process, slash != 0 ? searchPath : 0, TRUE);
		CONTEXT context = *info->ContextRecord;
		STACKFRAME64 frame;
		memset(&frame, 0, sizeof(frame));
		frame.AddrPC.Offset = context.Eip;
		frame.AddrPC.Mode = AddrModeFlat;
		frame.AddrFrame.Offset = context.Ebp;
		frame.AddrFrame.Mode = AddrModeFlat;
		frame.AddrStack.Offset = context.Esp;
		frame.AddrStack.Mode = AddrModeFlat;
		for (int depth = 0; depth < 40; ++depth)
		{
			if (!stackWalk(IMAGE_FILE_MACHINE_I386, process, GetCurrentThread(), &frame, &context, 0, tableAccess, moduleBase, 0) || frame.AddrPC.Offset == 0)
			{
				break;
			}
			char buffer[sizeof(SYMBOL_INFO) + 256];
			SYMBOL_INFO* const symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
			memset(buffer, 0, sizeof(buffer));
			symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
			symbol->MaxNameLen = 255;
			DWORD64 offset = 0;
			const char* name = symFromAddr(process, frame.AddrPC.Offset, &offset, symbol) ? symbol->Name : "?";
			IMAGEHLP_LINE64 line;
			memset(&line, 0, sizeof(line));
			line.SizeOfStruct = sizeof(line);
			DWORD column = 0;
			if (symGetLine != 0 && symGetLine(process, frame.AddrPC.Offset, &column, &line))
			{
				fprintf(log, "#   0x%08llX %s+0x%llX %s(%lu)\n", frame.AddrPC.Offset, name, offset, line.FileName, line.LineNumber);
			}
			else
			{
				fprintf(log, "#   0x%08llX %s+0x%llX\n", frame.AddrPC.Offset, name, offset);
			}
		}
		fflush(log);
		return EXCEPTION_CONTINUE_SEARCH;
	}

	void SeSelfTest_Open()
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		test.m_checked = 1;
		char path[MAX_PATH];
		const DWORD length = GetEnvironmentVariableA("SART_SELFTEST_LOG", path, sizeof(path));
		// shared for reading: the test runner watches the file while the game writes it
		test.m_pLog = length != 0 && length < sizeof(path) ? _fsopen(path, "w", _SH_DENYWR) : 0;
		if (test.m_pLog == 0)
		{
			return;
		}
		char seconds[32];
		const DWORD secondsLength = GetEnvironmentVariableA("SART_SELFTEST_SECONDS", seconds, sizeof(seconds));
		test.m_quitAfter = secondsLength != 0 && secondsLength < sizeof(seconds) ? atof(seconds) : 0.0;
		char race[8];
		const DWORD raceLength = GetEnvironmentVariableA("SART_SELFTEST_RACE", race, sizeof(race));
		SetUnhandledExceptionFilter(SeSelfTest_CrashFilter);
		test.m_waitForRace = raceLength != 0 && raceLength < sizeof(race) && race[0] != '0' ? 1u : 0u;
		LARGE_INTEGER value;
		QueryPerformanceFrequency(&value);
		test.m_frequency = value.QuadPart;
		QueryPerformanceCounter(&value);
		test.m_start = value.QuadPart;
		test.m_secondStart = value.QuadPart;
		test.m_lastFrame = value.QuadPart;
		test.m_blendSends = SeTickRate::g_statBlendSends;
		char capture[128];
		const DWORD captureLength = GetEnvironmentVariableA("SART_CAPTURE", capture, sizeof(capture));
		const DWORD dirLength = GetEnvironmentVariableA("SART_CAPTURE_DIR", test.m_captureDir, sizeof(test.m_captureDir));
		if (captureLength != 0 && captureLength < sizeof(capture) && dirLength != 0 && dirLength < sizeof(test.m_captureDir))
		{
			char* context = 0;
			for (char* item = strtok_s(capture, ",; ", &context); item != 0 && test.m_captureCount < 8; item = strtok_s(0, ",; ", &context))
			{
				// "12" is 12 s after racing starts; "350m" is when the first car's race distance (along the navigation
				// lines, SlFrameProfile_SetMark) reaches 350 m: the same place on the track every run; "17s" is 17 s after
				// the game started (before the race, e.g. the pre-race camera)
				const size_t length = strlen(item);
				const char last = length != 0 ? item[length - 1] : 0;
				test.m_captureMetres[test.m_captureCount] = last == 'm' || last == 'M' ? 1u : (last == 's' || last == 'S' ? 2u : 0u);
				test.m_captureAt[test.m_captureCount++] = atof(item);
			}
			char frames[16];
			const DWORD framesLength = GetEnvironmentVariableA("SART_CAPTURE_FRAMES", frames, sizeof(frames));
			test.m_captureFrames = framesLength != 0 && framesLength < sizeof(frames) ? static_cast<unsigned int>(atoi(frames)) : 60u;
			test.m_capture = test.m_captureCount != 0 ? 1u : 0u;
			CreateDirectoryA(test.m_captureDir, 0);
		}
		fprintf(test.m_pLog, "# uncapped=%u\n", SeTickRate::g_uncapped);
		fprintf(test.m_pLog, "# paced=%u\n", SeTickRate::g_uncapped != 0 ? SeApp_Paced() : 0u);
		fprintf(test.m_pLog, "# tickgroups=%u rate=%u\n", SeTickRate::g_tickGroups, SeTickRate::g_rate);
		fprintf(test.m_pLog, "time,frames,renderOnly,updates,steps,simTime,maxFrameMs,blendSends,trackedNodes,race\n");
		fflush(test.m_pLog);
	}

	void SeSelfTest_WriteProfile(FILE* log);

	// before each frame of the running loop renders (after its update, if it has one): tags it for a capture with
	// the clock's steps so far and alpha (the capped loop shows each update whole, alpha 1)
	// sampled: the counter alpha was taken at (0: now)
	void SeSelfTest_BeforeRender(unsigned int updated, __int64 sampled)
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		if (test.m_checked == 0)
		{
			SeSelfTest_Open();
		}
		if (test.m_capture == 0)
		{
			return;
		}
		LARGE_INTEGER value;
		QueryPerformanceCounter(&value);
		if (sampled != 0)
		{
			value.QuadPart = sampled;
		}
		if (updated != 0)
		{
			const unsigned int steps = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameSteps;
			test.m_stepCount += steps != 0xFFFFFFFFu ? steps : 1u;
		}
		float alpha = SeTickRate::g_uncapped != 0 ? SeTickRate::g_alpha : 1.0f;
		unsigned int shownTick = test.m_stepCount;
		if (SeTickRate::g_tickGroups != 0)
		{
			// the tick groups: the time shown in fast ticks, tagged in 60 Hz steps and the fraction of the next
			const unsigned int perBase = SeTickRate::TicksPerBaseTick();
			const double shown = (static_cast<double>(g_SeApp_fastTicks) + static_cast<double>(alpha)) / static_cast<double>(perBase);
			shownTick = static_cast<unsigned int>(shown);
			alpha = static_cast<float>(shown - static_cast<double>(shownTick));
		}
		SlDisplay_CaptureTag(value.QuadPart, shownTick, alpha, updated == 0 ? 1u : 0u);
	}

	// the uncapped loop starts a tick's update late milliseconds after the tick fell due
	void SeSelfTest_TickStarted(double late)
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		++test.m_ticksTimed;
		if (late <= 1.0)
		{
			++test.m_ticksOnTime;
		}
		test.m_tickLateSum += late;
		if (late > test.m_tickLateMax)
		{
			test.m_tickLateMax = late;
		}
	}

	// after each update (the slow tick's end): the physics bodies hashed into the determinism check, logged every
	// 60 updates ("# simhash <updates> <race state> <hash>")
	void SeSelfTest_AfterUpdate()
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		if (test.m_pLog == 0)
		{
			return;
		}
		// counted from the update racing began in (loading runs on its own threads, so before it the runs differ)
		static unsigned int racing = 0;
		if (racing == 0 && SeTickRate::g_statRace >= 2)
		{
			racing = 1;
			g_SeApp_simHash = 2166136261u;
			g_SeApp_simUpdates = 0;
		}
		g_SeApp_simHash = (g_SeApp_simHash ^ SePhysicsManager_HashBodies()) * 16777619u;
		++g_SeApp_simUpdates;
		if (g_SeApp_simUpdates % 60 == 0)
		{
			fprintf(test.m_pLog, "# simhash %u %u %08x\n", g_SeApp_simUpdates, SeTickRate::g_statRace, g_SeApp_simHash);
		}
	}

	// after each frame of the running loop; updated: the frame ran the update and the clock
	void SeSelfTest_Frame(unsigned int updated)
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		if (test.m_checked == 0)
		{
			SeSelfTest_Open();
		}
		if (test.m_pLog == 0)
		{
			return;
		}
		LARGE_INTEGER value;
		QueryPerformanceCounter(&value);
		const __int64 now = value.QuadPart;
		const double frame = static_cast<double>(now - test.m_lastFrame) / static_cast<double>(test.m_frequency);
		test.m_lastFrame = now;
		if (test.m_capture != 0 && test.m_captureNext < test.m_captureCount)
		{
			const double sinceStart = static_cast<double>(now - test.m_start) / static_cast<double>(test.m_frequency);
			if (test.m_racingFrom == 0.0 && (test.m_waitForRace == 0 || SeTickRate::g_statRace >= 2))
			{
				test.m_racingFrom = sinceStart;
			}
			const double at = test.m_captureAt[test.m_captureNext];
			const unsigned int kind = test.m_captureMetres[test.m_captureNext];
			const bool due = kind == 1 ? SlFrameProfile_GetMark() >= at : (kind == 2 ? sinceStart >= at : sinceStart - test.m_racingFrom >= at);
			if ((test.m_racingFrom != 0.0 || kind == 2) && due && SlDisplay_CaptureBusy() == 0)
			{
				char folder[MAX_PATH];
				_snprintf_s(folder, sizeof(folder), _TRUNCATE, "%s\\burst_%u", test.m_captureDir, test.m_captureNext);
				SlDisplay_CaptureBegin(folder, test.m_captureFrames);
				fprintf(test.m_pLog, "# capture %u %.3f %.1fm\n", test.m_captureNext, sinceStart, SlFrameProfile_GetMark());
				++test.m_captureNext;
			}
		}
		if (frame > test.m_maxFrame)
		{
			test.m_maxFrame = frame;
		}
		++test.m_frames;
		++g_SeApp_ManagerProfileFrames;
		if (updated != 0)
		{
			++test.m_updates;
			const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
			if (clock->m_frameSteps != 0xFFFFFFFFu)
			{
				test.m_steps += clock->m_frameSteps;
			}
			test.m_simTime += clock->m_frameTime;
		}
		else
		{
			++test.m_renderOnly;
		}
		if (now - test.m_secondStart < test.m_frequency)
		{
			return;
		}
		const double elapsed = static_cast<double>(now - test.m_start) / static_cast<double>(test.m_frequency);
		fprintf(test.m_pLog, "%.3f,%u,%u,%u,%u,%.5f,%.2f,%u,%u,%u\n", elapsed, test.m_frames, test.m_renderOnly, test.m_updates,
			test.m_steps, test.m_simTime, test.m_maxFrame * 1000.0, SeTickRate::g_statBlendSends - test.m_blendSends,
			SeTickRate::g_statTrackedNodes, SeTickRate::g_statRace);
		fprintf(test.m_pLog, "# poses %.3f sampled %u blended %u ms %.1f\n", elapsed, SeTickRate::g_statPoseSamples, SeTickRate::g_statPoseBlends,
			SeTickRate::g_statPoseSeconds * 1000.0);
		if (SlFrameProfile_Active() != 0)
		{
			// "# timing <time> <frames> main a/m update a/m build a/m sync a/m render a/m rendercpu a/m idle a/m limit a/m present a/m gpu a/m gpuqueue a/m stall a/m"
			// (ms, average/maximum over the frames written in the last second; see SlFrameProfile.h)
			double averages[kSlFrameProfile_Columns];
			double maxima[kSlFrameProfile_Columns];
			const unsigned int profiled = SlFrameProfile_TakeSummary(averages, maxima);
			static const char* const kNames[kSlFrameProfile_Columns] = { "main", "update", "build", "sync", "render", "rendercpu", "idle",
				"limit", "present", "gpu", "gpuqueue", "stall" };
			fprintf(test.m_pLog, "# timing %.3f %u", elapsed, profiled);
			for (int i = 0; i < kSlFrameProfile_Columns; ++i)
			{
				fprintf(test.m_pLog, " %s %.2f/%.2f", kNames[i], averages[i], maxima[i]);
			}
			fprintf(test.m_pLog, "\n");
		}
		if (test.m_ticksTimed != 0)
		{
			// "# pacing <time> <ticks> <on time> <average late> <most late>": ticks started within 1 ms of falling due (ms)
			fprintf(test.m_pLog, "# pacing %.3f %u %u %.3f %.3f\n", elapsed, test.m_ticksTimed, test.m_ticksOnTime,
				test.m_tickLateSum / static_cast<double>(test.m_ticksTimed), test.m_tickLateMax);
			test.m_ticksTimed = 0;
			test.m_ticksOnTime = 0;
			test.m_tickLateSum = 0.0;
			test.m_tickLateMax = 0.0;
		}
		if (SeTickRate::g_tickGroups != 0)
		{
			// "# fast <time> <recorded> <skipped> <flags> <held: slot cap reserve> <render us> <build us> <caught up>": fast
			// ticks that recorded the scene and cameras, and skipped; passes that built no frame, by the reason; the
			// estimates; 60 Hz ticks taken by a longer slow update (catching up); <ring waits> <ring wait ms>: the times the
			// game thread found the render command ring full and waited for the render thread (a GPU stall reaching it)
			LARGE_INTEGER frequency;
			QueryPerformanceFrequency(&frequency);
			fprintf(test.m_pLog, "# fast %.3f %u %u %x %u %u %u %u %u %u %u %.3f %u %.3f %.3f\n", elapsed, SeTickRate::g_statFastRecorded, SeTickRate::g_statFastSkipped,
				SeTickRate::g_statFastSkipFlags, SeTickRate::g_statHeldSlot, SeTickRate::g_statHeldCap, SeTickRate::g_statHeldReserve,
				SeTickRate::g_statRenderEstimateUs, SeTickRate::g_statBuildEstimateUs, SeTickRate::g_statCatchUp, g_SlRenderer_ringWaits,
				static_cast<double>(g_SlRenderer_ringWaitTicks) * 1000.0 / static_cast<double>(frequency.QuadPart), g_SeApp_statMustBuild,
				static_cast<double>(g_SeApp_statMustWait) * 1000.0 / static_cast<double>(frequency.QuadPart),
				static_cast<double>(g_SeApp_statSyncMax) * 1000.0 / static_cast<double>(frequency.QuadPart));
			g_SeApp_statMustBuild = 0;
			g_SeApp_statMustWait = 0;
			g_SeApp_statSyncMax = 0;
			SeTickRate::g_statCatchUp = 0;
			g_SlRenderer_ringWaits = 0;
			g_SlRenderer_ringWaitTicks = 0;
			SeTickRate::g_statFastRecorded = 0;
			SeTickRate::g_statFastSkipped = 0;
			SeTickRate::g_statHeldSlot = 0;
			SeTickRate::g_statHeldCap = 0;
			SeTickRate::g_statHeldReserve = 0;
		}
		if (SeTickRate::g_uncapped != 0)
		{
			// "# cams <time> <records that snapped> <reasons> <frames that cut>", this second
			fprintf(test.m_pLog, "# cams %.3f %u %x %u\n", elapsed, SeTickRate::g_statCamSnaps, SeTickRate::g_statCamSnapFlags,
				SeTickRate::g_statCamCuts);
			SeTickRate::g_statCamSnaps = 0;
			SeTickRate::g_statCamSnapFlags = 0;
			SeTickRate::g_statCamCuts = 0;
			// "# hud <time> <moved> <turned> <scaled> <animated>": HUD markers and animations at the frame's time,
			// summed over this second's frames
			fprintf(test.m_pLog, "# hud %.3f %u %u %u %u\n", elapsed, SeTickRate::g_statHudMoved, SeTickRate::g_statHudTurned,
				SeTickRate::g_statHudScaled, SeTickRate::g_statHudAnimated);
			SeTickRate::g_statHudMoved = 0;
			SeTickRate::g_statHudTurned = 0;
			SeTickRate::g_statHudScaled = 0;
			SeTickRate::g_statHudAnimated = 0;
			// "# water <time> <views> <shifted>": water views drawn, and moved back to the frame's time
			fprintf(test.m_pLog, "# water %.3f %u %u\n", elapsed, SeTickRate::g_statWaterViews, SeTickRate::g_statWaterShifted);
			SeTickRate::g_statWaterViews = 0;
			SeTickRate::g_statWaterShifted = 0;
			// "# fades <time> <sends> <references> <visibility>": entity colour changes sent blended to the frame's time;
			// particle references sent blended; race visibility colours drawn blended; frames the track's racer positions
			// were sent at the frame's time; skid mark tips drawn for physics steps; water quads drawn with a moving fill
			// at the frame's time; light-set blends drawn at the frame's time; screen splashes and portals drawn at the frame's time; vehicle lights and tank tracks drawn at the frame's time; mini maps drawn with the camera at the frame's time; cameras blended over a whole 60 Hz tick
			fprintf(test.m_pLog, "# fades %.3f %u %u %u %u %u %u %u %u %u %u %u\n", elapsed, SeTickRate::g_statColourBlends, SeTickRate::g_statReferenceBlends,
				SeTickRate::g_statVisibilityBlends, SeTickRate::g_statRacerFrames, SeTickRate::g_statSkidTips, SeTickRate::g_statFillFrames,
				SeTickRate::g_statLightSetFrames, SeTickRate::g_statScreenFrames, SeTickRate::g_statVehicleFrames,
				SeTickRate::g_statMapFrames, SeTickRate::g_statCamSpans);
			SeTickRate::g_statMapFrames = 0;
			SeTickRate::g_statCamSpans = 0;
			SeTickRate::g_statScreenFrames = 0;
			SeTickRate::g_statVehicleFrames = 0;
			SeTickRate::g_statFillFrames = 0;
			SeTickRate::g_statLightSetFrames = 0;
			SeTickRate::g_statRacerFrames = 0;
			SeTickRate::g_statSkidTips = 0;
			SeTickRate::g_statColourBlends = 0;
			SeTickRate::g_statReferenceBlends = 0;
			SeTickRate::g_statVisibilityBlends = 0;
		}
		fflush(test.m_pLog);
		test.m_secondStart = now;
		test.m_frames = 0;
		test.m_renderOnly = 0;
		test.m_updates = 0;
		test.m_steps = 0;
		test.m_simTime = 0.0;
		test.m_maxFrame = 0.0;
		test.m_blendSends = SeTickRate::g_statBlendSends;
		if (SeTickRate::g_statRace > test.m_raceSeen)
		{
			// "# race 1 <time>": the race is set up; "# race 2 <time>": racing; "# race 3 <time>": the race is over
			test.m_raceSeen = SeTickRate::g_statRace;
			fprintf(test.m_pLog, "# race %u %.3f\n", test.m_raceSeen, elapsed);
			if (test.m_raceSeen == 2)
			{
				SeManagerProfile_Reset();  // the manager costs are counted while racing
			}
			if (test.m_raceSeen == 1 || (test.m_raceSeen >= 2 && test.m_timedFrom == 0.0))
			{
				test.m_timedFrom = elapsed;
			}
		}
		if (SeTickRate::g_statRespots != test.m_respotsSeen)
		{
			// "# respot <time> <respots> <nodes snapped> <window cameras snapped>", all counted from the start
			test.m_respotsSeen = SeTickRate::g_statRespots;
			fprintf(test.m_pLog, "# respot %.3f %u %u %u\n", elapsed, SeTickRate::g_statRespots, SeTickRate::g_statSnapNodes,
				SeTickRate::g_statSnapCameras);
		}
		if (SeTickRate::g_statFeel[0] != 0)
		{
			// "# feel <time> <racing second> <car>:<speed>,<race distance>,<laps>,<position>,<last lap> ..."
			fprintf(test.m_pLog, "# feel %.3f %s\n", elapsed, SeTickRate::g_statFeel);
			SeTickRate::g_statFeel[0] = 0;
		}
		const bool timedDone = test.m_quitAfter > 0.0 && elapsed - test.m_timedFrom >= test.m_quitAfter &&
			(test.m_waitForRace == 0 || test.m_raceSeen >= 2);  // the race itself is always reached
		// waiting for a race that does not come: give up after two minutes
		const bool gaveUp = test.m_waitForRace != 0 && test.m_raceSeen < 2 && elapsed >= 120.0;
		// the benchmark window (SART_BENCH) passed: the game closes at once
		const bool benchDone = SlFrameProfile_BenchDone() != 0;
		if ((timedDone || gaveUp || benchDone) && test.m_quitting == 0)
		{
			test.m_quitting = 1;
			if (gaveUp)
			{
				fprintf(test.m_pLog, "# no race\n");
			}
			if (benchDone)
			{
				fprintf(test.m_pLog, "# bench done %.3f\n", elapsed);
			}
			SeSelfTest_WriteProfile(test.m_pLog);
			// "# skincheck <meshes checked> <meshes that differed>" (SART_SKINCHECK)
			fprintf(test.m_pLog, "# skincheck %u %u\n", g_SlModel_skinChecked, g_SlModel_skinMismatched);
			fprintf(test.m_pLog, "# quit\n");
			fflush(test.m_pLog);
			SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Quit);
		}
	}

	// "# profile <phase> <ms per update> <max ms> <calls> <name>", the costliest first: the update phases per update,
	// render per frame ("# profile frames <updates> <frames>" first)
	void SeSelfTest_WriteProfile(FILE* log)
	{
		if (g_SeApp_ManagerProfileCount == 0 || g_SeApp_ManagerProfileUpdates == 0)
		{
			return;
		}
		static const char* const kPhases[SeManagerProfile_Phases] = { "pre", "update", "post", "sync", "render", "app", "clock" };
		fprintf(log, "# profile frames %u %u\n", g_SeApp_ManagerProfileUpdates, g_SeApp_ManagerProfileFrames);
		bool written[sizeof(g_SeApp_ManagerProfile) / sizeof(g_SeApp_ManagerProfile[0])] = {};
		for (unsigned int n = 0; n < g_SeApp_ManagerProfileCount; ++n)
		{
			int best = -1;
			for (unsigned int i = 0; i < g_SeApp_ManagerProfileCount; ++i)
			{
				if (!written[i] && (best < 0 || g_SeApp_ManagerProfile[i].m_total > g_SeApp_ManagerProfile[best].m_total))
				{
					best = static_cast<int>(i);
				}
			}
			written[best] = true;
			const SeManagerProfileEntry& entry = g_SeApp_ManagerProfile[best];
			const unsigned int per = entry.m_phase == SeManagerProfile_Render
				? (g_SeApp_ManagerProfileFrames != 0 ? g_SeApp_ManagerProfileFrames : 1) : g_SeApp_ManagerProfileUpdates;
			const double each = SlFrameProfile_Ms(entry.m_total) / per;
			if (each < 0.005 && n >= 10)
			{
				continue;
			}
			fprintf(log, "# profile %s %.3f %.3f %u %s\n", kPhases[entry.m_phase], each, SlFrameProfile_Ms(entry.m_max), entry.m_calls,
				entry.m_name);
		}
		// "# order <phase> <index> <name>": the managers each update phase calls, in order
		for (unsigned int phase = 0; phase < 3; ++phase)
		{
			const SeManagerCallbackList& list = SeApp::ms_pSingleton->m_callbacks[phase];
			for (long i = 0; i < list.m_count; ++i)
			{
				fprintf(log, "# order %s %ld %s\n", kPhases[phase], i, SeManagerProfile_Name(list.m_ppManagers[i]));
			}
		}
	}

	void SeSelfTest_Close()
	{
		SeSelfTest& test = g_SeApp_SelfTest;
		SlFrameProfile_Close();
		if (test.m_pLog != 0)
		{
			fprintf(test.m_pLog, "# closed\n");
			fclose(test.m_pLog);
			test.m_pLog = 0;
		}
	}
}

// SeWindow.cpp: before each uncapped frame renders, the blend between the last two ticks for the camera and the
// entities that moved
void SeWindowManager_InterpolateRenderFrame();
// the particles stepped on each display frame (SeParticleManager.h)
extern unsigned int g_SeParticle_FrameSim;
int SeParticleManager_FrameSimEnabled();
void SeParticleManager_FrameEnd();

namespace
{
	// the uncapped loop's timeline (RunUncappedFrame)
	SeFrameScheduler g_SeApp_Scheduler;
	__int64 g_SeApp_CounterFrequency;
	__int64 g_SeApp_LastFrameCounter;
}

// Plan A's loop (docs/UncappedFrameRatePlanA_Interpolation.docx 4.1): the update half at most once a
// display frame, when a 60 Hz tick is due on the real-time timeline. The clock runs just before the
// update and takes exactly the ticks the scheduler counted as its whole 1/60 s steps; a frame owing
// more than one tick runs one update and the clock's multi-step catches up, as the capped game did,
// and the blend then spans those steps. Other frames only render: the render path redraws the
// retained scene, re-submits the immediate mode prims and presents.
void SeApp::RunUncappedFrame()
{
	static int tickGroups = -1;
	if (tickGroups < 0)
	{
		// SART_TICKGROUPS=0: Plan A's loop. The fast rate is 240 Hz (60 in the original's loop, SART_UNCAPPED=0);
		// SART_SIMRATE overrides it for debugging: 60, 120, 240 or auto (240, stepped down between races when the
		// machine cannot keep up: the rate ladder).
		const char* const groups = getenv("SART_TICKGROUPS");
		tickGroups = groups != 0 && groups[0] == '0' ? 0 : 1;
		if (tickGroups != 0)
		{
			const char* const rateText = getenv("SART_SIMRATE");
			SeTickRate::g_rateAuto = rateText != 0 && (rateText[0] == 'a' || rateText[0] == 'A') ? 1u : 0u;
			const int rate = SeTickRate::g_rateAuto != 0 ? 240
				: (rateText != 0 ? atoi(rateText) : (SeTickRate::g_uncapped != 0 ? 240 : static_cast<int>(SeTickRate::kBaseRate)));
			SeTickRate::g_rate = rate == 120 || rate == 240 ? static_cast<unsigned int>(rate) : SeTickRate::kBaseRate;
			SeTickRate::g_rateWanted = SeTickRate::g_rate;
			const char* const noConvert = getenv("SART_NOCONVERT");
			SeTickRate::g_noConvert = noConvert != 0 ? static_cast<unsigned int>(atoi(noConvert)) : 0u;
			SeInterpolation::MaxSpan() = SeTickRate::TicksPerBaseTick();
		}
		SeTickRate::g_tickGroups = static_cast<unsigned int>(tickGroups);
	}
	if (tickGroups != 0)
	{
		RunTickGroupFrame();
		return;
	}
	LARGE_INTEGER counter;
	QueryPerformanceCounter(&counter);
	if (g_SeApp_CounterFrequency == 0)
	{
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		g_SeApp_CounterFrequency = frequency.QuadPart;
		// the most ticks owed before the backlog is dropped: the clock's 0.066 s clamp
		g_SeApp_Scheduler.Configure(g_SeApp_CounterFrequency, SeTickRate::kBaseRate, 4);
		g_SeApp_LastFrameCounter = counter.QuadPart;
	}
	const unsigned int paced = SeApp_Paced();
	__int64 slotWait = 0;
	// paced: every frame is built once the render thread has finished the last one, so each frame's blend is
	// sampled the same time before it is shown (building while the render thread still draws, as burst mode does,
	// would sample some frames a whole draw earlier than others: judder). The wait ends early when a tick falls due,
	// which then starts on time and builds its frame once the render thread can take it.
	const __int64 nextDeadline = g_SeApp_Scheduler.NextDeadline();
	if (paced != 0 && nextDeadline > counter.QuadPart && SlRenderer_FrameSlotFree() == 0)
	{
		const __int64 waitStart = counter.QuadPart;
		SlRenderer_WaitFrameSlot(g_SeApp_Scheduler.NextDeadline());
		QueryPerformanceCounter(&counter);
		slotWait = counter.QuadPart - waitStart;
	}
	const __int64 now = counter.QuadPart;
	SeTickRate::g_renderDt = static_cast<float>(static_cast<double>(now - g_SeApp_LastFrameCounter) / static_cast<double>(g_SeApp_CounterFrequency));
	g_SeApp_LastFrameCounter = now;
	const unsigned int due = g_SeApp_Scheduler.BeginFrame(now);
	SlFrameProfile_BeginFrame(due == 0 ? 1u : 0u);
	SlFrameProfile_AddSyncWait(slotWait);  // waiting for the render thread, wherever it happens
	if (due != 0)
	{
		SeSelfTest_TickStarted(static_cast<double>(now - g_SeApp_Scheduler.LastDeadline()) * 1000.0 / static_cast<double>(g_SeApp_CounterFrequency));
		SeTickRate::g_renderOnlyFrame = 0;
		++SeTickRate::g_simTick;
		// the clock first, taking exactly the steps the scheduler counted, so the update advances the game as far as
		// real time went (the original measures the frame at its end, for the next update, averaged over 10 frames);
		// the update and the synchronised update see the same frame time as in the original order
		SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
		SeTickRate::g_clockSteps = due;
		const __int64 updateStart = SlFrameProfile_Now();
		clock->OnSynchronisedUpdateClock();
		SeTickRate::g_clockSteps = 0;
		RunSimulationTick();
		const __int64 updateEnd = SlFrameProfile_Now();
		const unsigned int steps = clock->m_frameSteps;
		SeTickRate::g_blendSpan = steps != 0xFFFFFFFFu && steps > 1 ? steps : 1;
		__int64 buildStart = updateEnd;
		if (paced != 0 && SlRenderer_FrameSlotFree() == 0)
		{
			// the tick ran while the render thread drew the last frame: its frame is built once that is done (the wait
			// counts as sync, the build not)
			SlRenderer_WaitFrameSlot(0);
			buildStart = SlFrameProfile_Now();
			SlFrameProfile_AddSyncWait(buildStart - updateEnd);
		}
		// the blend measured when the frame is built (with a paced wait, later than the tick)
		const __int64 sampled = paced != 0 ? buildStart : now;
		SeTickRate::g_alpha = g_SeApp_Scheduler.Alpha(sampled);
		SeSelfTest_BeforeRender(1, sampled);
		SeWindowManager_InterpolateRenderFrame();
		RenderManagers();
		const __int64 buildEnd = SlFrameProfile_Now();
		OnSynchronisedUpdate();
		SlFrameProfile_EndFrame(updateEnd - updateStart + SlFrameProfile_Now() - buildEnd, buildEnd - updateEnd + slotWait);
		SeSelfTest_Frame(1);
	}
	else
	{
		SeTickRate::g_renderOnlyFrame = 1;
		SeTickRate::g_alpha = g_SeApp_Scheduler.Alpha(now);
		SeSelfTest_BeforeRender(0, now);
		const __int64 buildStart = SlFrameProfile_Now();
		SeWindowManager_InterpolateRenderFrame();
		RenderManagers();
		SlFrameProfile_EndFrame(0, SlFrameProfile_Now() - buildStart + slotWait);
		SeTickRate::g_renderOnlyFrame = 0;
		SeSelfTest_Frame(0);
	}
}

// Plan C's loop (docs/UncappedFrameRatePlanC_240Hz.docx 3): ticks on the fast rate's real-time timeline. Each fast
// tick is one physics step (SlPhysicsManager::Tick: the step and its listeners: racers, cameras, weapons, game types).
// The slow group keeps its 60 Hz order around them: the fast tick that begins a 60 Hz tick runs the clock and the
// pre-update first (input, the game manager, the physics listeners' OnPreUpdate), the one that ends it runs the rest
// of the update after its step (the physics listeners' OnPostUpdate, the game, the managers), as the original update
// ran its steps between the two. A fast tick that does not end a 60 Hz tick brings the moved nodes' world matrices
// and the cameras up to date for the interpolation. At 60 every tick begins and ends a 60 Hz tick: the original order.
// A frame is built after each 60 Hz tick (its synchronised update must follow its render, as in the original), and
// otherwise whenever the render thread is free; ticks that fell due run first.
extern double g_SlDisplay_MinPresentTime;
extern unsigned int g_SlDisplay_MainThreadCap;

namespace
{
	__int64 g_SeApp_lastSubmit;      // when the last frame was handed to the render thread (0: measured)
	__int64 g_SeApp_renderEstimate;  // how long the render thread takes with a frame (quick to rise, slow to fall)
	__int64 g_SeApp_buildEstimate;   // how long the main thread takes to build the 60 Hz tick's frame (likewise)
	__int64 g_SeApp_nextBuild;       // the frame cap's next frame (0: none yet)
	__int64 g_SeApp_roBuildEstimate; // how long the main thread takes to build a render-only frame (likewise)
	__int64 g_SeApp_syncEstimate;    // how long the 60 Hz tick's synchronised update takes (likewise)

	// the render thread's time for the last frame, once it is done with it
	void SeApp_TickGroupRenderEstimate()
	{
		const __int64 freed = SlRenderer_FrameSlotFreedAt();
		if (g_SeApp_lastSubmit == 0 || freed <= g_SeApp_lastSubmit)
		{
			return;
		}
		const __int64 sample = freed - g_SeApp_lastSubmit;
		g_SeApp_lastSubmit = 0;
		g_SeApp_renderEstimate += sample > g_SeApp_renderEstimate ? (sample - g_SeApp_renderEstimate) / 2 : -(g_SeApp_renderEstimate - sample) / 8;
	}

	void SeApp_TickGroupBuildTime(__int64 sample)
	{
		g_SeApp_buildEstimate += sample > g_SeApp_buildEstimate ? (sample - g_SeApp_buildEstimate) / 2 : -(g_SeApp_buildEstimate - sample) / 8;
	}

	void SeApp_TickGroupEstimate(__int64* estimate, __int64 sample)
	{
		*estimate += sample > *estimate ? (sample - *estimate) / 2 : -(*estimate - sample) / 8;
	}

	// whether main-thread work of the given cost, started at now, ends in time for the next tick (0.8 ms late at most:
	// the pacing target is a millisecond, and the estimate leans to the longest); work that could never fit between two ticks, or ticks already
	// owed, do not wait
	unsigned int SeApp_TickGroupFits(__int64 now, __int64 cost)
	{
		const double period = static_cast<double>(g_SeApp_CounterFrequency) / static_cast<double>(SeTickRate::g_rate);
		if (g_SeApp_fastPending != 0 || static_cast<double>(cost) >= period * 0.9 || SeApp_FitBuild() == 0)
		{
			return 1;
		}
		return now + cost <= g_SeApp_Scheduler.NextDeadline() + g_SeApp_CounterFrequency * 8 / 10000 ? 1u : 0u;
	}

	// when a frame without a 60 Hz tick's end may be built, the render thread being free: the frame cap's time; never
	// (until the tick) when the frame would still be drawing when the 60 Hz tick's frame must start for the tick after
	// it to run on time (a tick less the frame's build and a millisecond; a quarter tick at least), as that frame would
	// wait for it and hold up the ticks after it
	__int64 SeApp_TickGroupBuildAt(__int64 now, unsigned int perBase)
	{
		__int64 at = now;
		if (g_SlDisplay_MinPresentTime > 0.0 && g_SeApp_nextBuild > at)
		{
			at = g_SeApp_nextBuild;
		}
		// a build that would hold up the next tick follows it
		const __int64 tickDue = g_SeApp_Scheduler.NextDeadline();
		if (at < tickDue && SeApp_TickGroupFits(at, g_SeApp_roBuildEstimate) == 0)
		{
			at = tickDue;
		}
		if (perBase > 1)
		{
			const double period = static_cast<double>(g_SeApp_CounterFrequency) / static_cast<double>(SeTickRate::g_rate);
			// (slow first: the 60 Hz tick is the next at phase 0, and its frame may start as late as the next one's)
			const unsigned int slowFirst = SeApp_SlowFirst();
			const unsigned int after = slowFirst != 0 ? (perBase - g_SeApp_fastPhase) % perBase : perBase - 1 - g_SeApp_fastPhase;
			const __int64 slowEnd = g_SeApp_Scheduler.NextDeadline() + static_cast<__int64>(period * static_cast<double>(after));
			__int64 slack = static_cast<__int64>(period * static_cast<double>(slowFirst != 0 ? perBase - 1 : 1u)) - g_SeApp_buildEstimate -
				g_SeApp_CounterFrequency / 1000;
			if (slack < static_cast<__int64>(period * 0.25))
			{
				slack = static_cast<__int64>(period * 0.25);
			}
			if (at + g_SeApp_renderEstimate > slowEnd + slack)
			{
				return 0x7FFFFFFFFFFFFFFFLL;
			}
		}
		return at;
	}

	// a frame was handed to the render thread at now: the cap's next one is a period after the last's (or now's, when
	// more than a period behind)
	void SeApp_TickGroupFrameBuilt(__int64 now)
	{
		g_SeApp_lastSubmit = now;
		if (g_SlDisplay_MinPresentTime > 0.0)
		{
			const __int64 period = static_cast<__int64>(g_SlDisplay_MinPresentTime * static_cast<double>(g_SeApp_CounterFrequency));
			if (g_SeApp_nextBuild == 0 || now - g_SeApp_nextBuild > period)
			{
				g_SeApp_nextBuild = now;
			}
			g_SeApp_nextBuild += period;
		}
	}
}

void SeApp::RunTickGroupFrame()
{
	if (SeTickRate::g_rateWanted != SeTickRate::g_rate && SeTickRate::g_raceLoaded == 0 && g_SeApp_fastPhase == 0)
	{
		// the rate ladder: a new rate between races, at a 60 Hz tick's start (the backlog dropped, the schedule anew)
		printf("[ladder] simulation rate %u -> %u Hz\n", SeTickRate::g_rate, SeTickRate::g_rateWanted);
		SeTickRate::g_rate = SeTickRate::g_rateWanted;
		SeInterpolation::MaxSpan() = SeTickRate::TicksPerBaseTick();
		g_SeApp_fastPending = 0;
		g_SeApp_stepsAhead = 0;
		if (g_SeApp_CounterFrequency != 0)
		{
			g_SeApp_Scheduler.Configure(g_SeApp_CounterFrequency, SeTickRate::g_rate, 4 * SeTickRate::TicksPerBaseTick());
		}
	}
	const unsigned int perBase = SeTickRate::TicksPerBaseTick();
	g_SeParticle_FrameSim = static_cast<unsigned int>(SeParticleManager_FrameSimEnabled());
	LARGE_INTEGER counter;
	QueryPerformanceCounter(&counter);
	if (g_SeApp_CounterFrequency == 0)
	{
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		g_SeApp_CounterFrequency = frequency.QuadPart;
		// the most ticks owed before the backlog is dropped: the clock's 0.066 s clamp
		g_SeApp_Scheduler.Configure(g_SeApp_CounterFrequency, SeTickRate::g_rate, 4 * perBase);
		g_SeApp_LastFrameCounter = counter.QuadPart;
	}
	const unsigned int paced = SeApp_Paced();
	if (paced != 0 && g_SlDisplay_MainThreadCap == 0)
	{
		g_SlDisplay_MainThreadCap = 1;
	}
	SeApp_TickGroupRenderEstimate();
	__int64 slotWait = 0;
	if (g_SeApp_fastPending == 0 && paced != 0)
	{
		// until a tick falls due, or a frame may be built: the render thread free, the cap's time come, and the frame
		// done before the 60 Hz tick ends (its frame must not wait for the render thread long)
		static SlPreciseWait wait;
		const __int64 waitStart = counter.QuadPart;
		for (;;)
		{
			const __int64 tickDue = g_SeApp_Scheduler.NextDeadline();
			if (counter.QuadPart >= tickDue)
			{
				break;
			}
			if (SlRenderer_FrameSlotFree() == 0)
			{
				SlRenderer_WaitFrameSlot(tickDue);
				QueryPerformanceCounter(&counter);
				SeApp_TickGroupRenderEstimate();
				continue;
			}
			if (g_SeApp_slowFramePending != 0)
			{
				// slow first: the 60 Hz tick's frame, the moment the render thread is free, unless it would hold up the
				// next tick and may follow it (the next is not the 60 Hz tick, which must follow the frame)
				if (g_SeApp_fastPhase == 0 || SeApp_TickGroupFits(counter.QuadPart, g_SeApp_buildEstimate + g_SeApp_syncEstimate) != 0)
				{
					break;
				}
				wait.Until(tickDue, 0);
				QueryPerformanceCounter(&counter);
				continue;
			}
			const __int64 buildAt = SeApp_TickGroupBuildAt(counter.QuadPart, perBase);
			if (buildAt <= counter.QuadPart)
			{
				break;
			}
			wait.Until(buildAt < tickDue ? buildAt : tickDue, 0);
			QueryPerformanceCounter(&counter);
		}
		slotWait = counter.QuadPart - waitStart;
	}
	const __int64 now = counter.QuadPart;
	g_SeApp_fastPending += g_SeApp_Scheduler.BeginFrame(now);
	if (g_SeApp_fastPending > 4 * perBase)
	{
		g_SeApp_fastPending = 4 * perBase;
		// the rate ladder: a tick-cap drop while racing (the racing ticks recent); repeated, the next race runs slower
		if (SeTickRate::g_racingTick != 0 && SeTickRate::g_simTick - SeTickRate::g_racingTick <= 2 * perBase &&
			++SeTickRate::g_raceCapDrops >= SeTickRate::kLadderDrops && SeTickRate::g_rateAuto != 0 &&
			SeTickRate::g_rateWanted == SeTickRate::g_rate && SeTickRate::g_rate > SeTickRate::kBaseRate)
		{
			SeTickRate::g_rateWanted = SeTickRate::g_rate / 2;
			printf("[ladder] %u tick-cap drops while racing: the next race at %u Hz\n", SeTickRate::g_raceCapDrops, SeTickRate::g_rateWanted);
		}
	}
	const double period = static_cast<double>(g_SeApp_CounterFrequency) / static_cast<double>(SeTickRate::g_rate);
	SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	unsigned int ticked = 0;
	unsigned int slowEnded = 0;
	unsigned int mustBuild = 0;
	const unsigned int slowFirst = SeApp_SlowFirst();
	const __int64 updateStart = SlFrameProfile_Now();
	__int64 profileApp = 0;
	while (g_SeApp_fastPending != 0)
	{
		if (slowFirst != 0 && g_SeApp_fastPhase == 0 && g_SeApp_slowFramePending != 0)
		{
			// slow first: the last 60 Hz tick's frame is still to build, and the next pre-update must follow it
			mustBuild = 1;
			break;
		}
		--g_SeApp_fastPending;
		LARGE_INTEGER tickStart;
		QueryPerformanceCounter(&tickStart);
		// this tick fell due as many periods before the last consumed one as are still pending after it
		const double due = static_cast<double>(g_SeApp_Scheduler.LastDeadline()) - static_cast<double>(g_SeApp_fastPending) * period;
		SeSelfTest_TickStarted((static_cast<double>(tickStart.QuadPart) - due) * 1000.0 / static_cast<double>(g_SeApp_CounterFrequency));
		++ticked;
		++SeTickRate::g_simTick;
		++g_SeApp_fastTicks;
		if (g_SeApp_fastPhase == 0)
		{
			// the 60 Hz tick begins: the clock (one 60 Hz step), then the pre-update (the physics manager last:
			// SlPhysicsManager::BeginTicks). Behind by two 60 Hz ticks or more (frames slower than 60 Hz), one update
			// takes the owed ticks' steps (at most the clamp's 4), as the capped clock gives a long frame several
			// steps, so the game keeps real time instead of slowing down; their physics steps run in this tick
			unsigned int slowSteps = 1;
			if (g_SeApp_fastPending + 1 >= 2 * perBase)
			{
				slowSteps = (g_SeApp_fastPending + 1) / perBase;
				slowSteps = slowSteps > 4 ? 4 : slowSteps;
				g_SeApp_fastPending -= (slowSteps - 1) * perBase;
				SeTickRate::g_statCatchUp += slowSteps - 1;
			}
			SeTickRate::g_clockSteps = slowSteps;
			clock->OnSynchronisedUpdateClock();
			SeTickRate::g_clockSteps = 0;
			PreUpdateManagers();
			const unsigned int frameSteps = clock->m_frameSteps;
			g_SeApp_stepsOwed = (frameSteps != 0xFFFFFFFFu ? frameSteps : 1u) * perBase;
			if (slowFirst != 0)
			{
				// the steps run ahead are this 60 Hz tick's; the rest (one, or more catching up) run now, then the
				// update (slow motion owing fewer than ran ahead: none)
				g_SeApp_stepsOwed = g_SeApp_stepsOwed > g_SeApp_stepsAhead ? g_SeApp_stepsOwed - g_SeApp_stepsAhead : 0u;
				g_SeApp_stepsAhead = 0;
				g_SeApp_fastPhase = perBase - 1;
			}
		}
		else if (slowFirst != 0)
		{
			// slow first: a step of the next 60 Hz tick, ahead of its pre-update (its place in that tick: 0 on)
			SeTickRate::g_fastTick = g_SeApp_stepsAhead;
			if (SePhysicsManager_TicksOpen() != 0)
			{
				SePhysicsManager_Tick();
				++g_SeApp_stepsAhead;
			}
			g_SeApp_fastPhase = g_SeApp_fastPhase + 1 >= perBase ? 0u : g_SeApp_fastPhase + 1;
			SeWindowManager_RecordFastTick();
			continue;
		}
		// one step a fast tick (slow motion owes fewer; the last tick takes any left over)
		const unsigned int last = g_SeApp_fastPhase + 1 >= perBase ? 1u : 0u;
		const unsigned int steps = last != 0 ? g_SeApp_stepsOwed : (g_SeApp_stepsOwed != 0 ? 1u : 0u);
		for (unsigned int i = 0; i < steps; ++i)
		{
			// SeTickRate::IsBaseTick: the 60 Hz tick's last step (a step's "this tick" flags are cleared there)
			// (the step's place in its 60 Hz tick; a last tick owing several ticks' steps ends one every perBase steps)
			SeTickRate::g_fastTick = last != 0 ? perBase - 1 - (steps - 1 - i) % perBase :
				(g_SeApp_fastPhase < perBase - 1 ? g_SeApp_fastPhase : perBase - 2);
			SePhysicsManager_Tick();
		}
		g_SeApp_stepsOwed -= steps;
		if (last == 0)
		{
			++g_SeApp_fastPhase;
			SeWindowManager_RecordFastTick();
			continue;
		}
		// the 60 Hz tick ends: the rest of the update
		g_SeApp_fastPhase = 0;
		SePhysicsManager_EndTicks();
		SeTickRate::g_inSlowUpdate = 1;
		if (SlFrameProfile_Active() != 0)
		{
			const __int64 profileStart = SlFrameProfile_Now();
			OnUpdate();
			profileApp = SlFrameProfile_Now() - profileStart;
			SeManagerProfile_Add(this, SeManagerProfile_AppUpdate, "SeApp::OnUpdate (the game)", profileApp);
			++g_SeApp_ManagerProfileUpdates;
		}
		else
		{
			OnUpdate();
		}
		UpdateManagers();
		PostUpdateManagers();
		SeSelfTest_AfterUpdate();
		SeTickRate::g_slowTickSim = SeTickRate::g_simTick;
		SeTickRate::g_inSlowUpdate = 0;
		++SeTickRate::g_slowUpdates;
		slowEnded = 1;
		if (slowFirst != 0)
		{
			// the next 60 Hz tick's steps may start (they run ahead of its pre-update, at the fast ticks to come)
			g_SeApp_fastPhase = 1;
			g_SeApp_stepsAhead = 0;
			SePhysicsManager_OpenTicks();
		}
		break;
	}
	const __int64 updateEnd = SlFrameProfile_Now();
	SeTickRate::g_renderDt = static_cast<float>(static_cast<double>(now - g_SeApp_LastFrameCounter) / static_cast<double>(g_SeApp_CounterFrequency));
	// the frame of a 60 Hz tick (just ended, or slow first: one still to build)
	const unsigned int slowFrame = (slowEnded != 0 || g_SeApp_slowFramePending != 0) ? 1u : 0u;
	if (paced != 0 && ((slowFrame == 0 && (SlRenderer_FrameSlotFree() == 0 || SeApp_TickGroupBuildAt(updateEnd, perBase) > updateEnd)) ||
		(slowFrame != 0 && slowFirst != 0 && mustBuild == 0 && (SlRenderer_FrameSlotFree() == 0 ||
			(g_SeApp_fastPhase != 0 && SeApp_TickGroupFits(updateEnd, g_SeApp_buildEstimate + g_SeApp_syncEstimate) == 0)))))
	{
		// slow first: the 60 Hz tick's frame waits for the render thread while the fast ticks go on (until the next
		// 60 Hz tick, which must follow it)
		g_SeApp_slowFramePending = slowFrame;
		if (SlRenderer_FrameSlotFree() == 0)
		{
			++SeTickRate::g_statHeldSlot;
		}
		else if (SeApp_TickGroupBuildAt(updateEnd, perBase) == 0x7FFFFFFFFFFFFFFFLL)
		{
			++SeTickRate::g_statHeldReserve;
		}
		else
		{
			++SeTickRate::g_statHeldCap;
		}
		SeTickRate::g_statRenderEstimateUs = static_cast<unsigned int>(g_SeApp_renderEstimate * 1000000 / g_SeApp_CounterFrequency);
		SeTickRate::g_statBuildEstimateUs = static_cast<unsigned int>(g_SeApp_buildEstimate * 1000000 / g_SeApp_CounterFrequency);
		// fast ticks only, and no frame may be built yet (the render thread still drawing, the cap, or the 60 Hz
		// tick's frame due before this one would be done): the next pass waits
		if (ticked != 0)
		{
			SlFrameProfile_BeginFrame(0);
			SlFrameProfile_EndFrame(updateEnd - updateStart, slotWait);
		}
		return;
	}
	g_SeApp_slowFramePending = 0;
	g_SeApp_LastFrameCounter = now;
	SlFrameProfile_BeginFrame(slowFrame == 0 ? 1u : 0u);
	SlFrameProfile_AddSyncWait(slotWait);
	SeTickRate::g_blendSpan = 1;
	__int64 buildStart = updateEnd;
	if (slowFrame != 0 && paced != 0 && SlRenderer_FrameSlotFree() == 0)
	{
		// the 60 Hz tick's frame waits for the render thread (its synchronised update follows the render)
		SlRenderer_WaitFrameSlot(0);
		buildStart = SlFrameProfile_Now();
		SlFrameProfile_AddSyncWait(buildStart - updateEnd);
		if (mustBuild != 0)
		{
			++g_SeApp_statMustBuild;
			g_SeApp_statMustWait += buildStart - updateEnd;
		}
	}
	const __int64 sampled = paced != 0 ? buildStart : now;
	// behind (ticks still owed): the newest tick whole
	SeTickRate::g_alpha = g_SeApp_fastPending != 0 ? 1.0f : g_SeApp_Scheduler.Alpha(sampled);
	SeTickRate::g_renderOnlyFrame = slowFrame == 0 ? 1u : 0u;
	SeSelfTest_BeforeRender(slowFrame, sampled);
	SeWindowManager_InterpolateRenderFrame();
	RenderManagers();
	const __int64 buildEnd = SlFrameProfile_Now();
	SeApp_TickGroupFrameBuilt(buildEnd);
	// the particles stepped for this frame: their synchronised update (it waits for the render thread's last frame)
	SeParticleManager_FrameEnd();
	if (slowFrame != 0)
	{
		SeApp_TickGroupBuildTime(buildEnd - buildStart);
	}
	else
	{
		SeApp_TickGroupEstimate(&g_SeApp_roBuildEstimate, buildEnd - buildStart);
	}
	if (slowFrame != 0)
	{
		const __int64 syncStart = SlFrameProfile_Now();
		OnSynchronisedUpdate();
		const __int64 syncTime = SlFrameProfile_Now() - syncStart;
		g_SeApp_statSyncMax = syncTime > g_SeApp_statSyncMax ? syncTime : g_SeApp_statSyncMax;
		SeApp_TickGroupEstimate(&g_SeApp_syncEstimate, syncTime);
	}
	SlFrameProfile_EndFrame(updateEnd - updateStart + SlFrameProfile_Now() - buildEnd, buildEnd - updateEnd + slotWait);
	SeTickRate::g_renderOnlyFrame = 0;
	SeSelfTest_Frame(slowFrame);
}

// one pass of the application loop, by state: 0 and 5 update and render every manager, stop the
// game while the limbo empties (dumping the leaks once it is), 1 closes the application and runs
// on in 5, 3 resumes (7), 4 gives up the time slice, 7 and 8 idle, 9 waits for every manager to let
// the update end and then exits the platform; a state 1 left behind stops the game. Nonzero while
// the loop should go on.
unsigned int SeApp::ExecuteTick()
{
	unsigned int more = 0;
	switch (m_state)
	{
	case SeAppState_Running:
	case SeAppState_Closing:
		if (SeTickRate::g_uncapped != 0 && m_state == SeAppState_Running)
		{
			RunUncappedFrame();
		}
		else
		{
			g_SeParticle_FrameSim = 0;
			const unsigned int profiled = m_state == SeAppState_Running ? 1u : 0u;
			if (profiled != 0)
			{
				SlFrameProfile_BeginFrame(0);
			}
			const __int64 updateStart = SlFrameProfile_Now();
			RunSimulationTick();
			const __int64 updateEnd = SlFrameProfile_Now();
			if (m_state == SeAppState_Running)
			{
				SeSelfTest_BeforeRender(1, 0);
			}
			RunFrameEnd();
			if (profiled != 0)
			{
				// RunFrameEnd: the render traversal, then the synchronised update and the clock (counted as update)
				SlFrameProfile_EndFrame(updateEnd - updateStart + g_SeApp_CappedSyncTicks, SlFrameProfile_Now() - updateEnd - g_SeApp_CappedSyncTicks);
			}
			if (m_state == SeAppState_Running)
			{
				SeSelfTest_Frame(1);
			}
		}
		more = 1;
		if (SeTickRate::g_uncapped == 0 || m_state != SeAppState_Running || g_SeApp_limboUpdates != g_SeApp_syncedUpdates)
		{
			g_SeApp_limboUpdates = g_SeApp_syncedUpdates;
			m_limbo.Advance();
		}
		Sl_SML::ResetAllocationCount();
		if (g_bExitGameRequestReceived != 0)
		{
			ms_pSingleton->SetAppState(SeAppState_Quit);
		}
		if (m_state == SeAppState_Closing)
		{
			if (LimboHasNodes() == 0)
			{
				ms_pSingleton->DumpNodeWatermark();
				more = 0;
			}
			if ((m_appFlags & 4) == 0)
			{
				const SeOnGameResult result = GameStop(m_gameStopAttempts++);
				switch (result.m_flags)
				{
				case SeOnGameResult::Fail:
				case SeOnGameResult::Fail | SeOnGameResult::Wait:
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 2143);
					SlDebugPrintf(SlDebugLevel_Error, "Game Stop Failure");
					// fall through
				case SeOnGameResult::Ok:
					SeNodeBase::ms_SystemIsInEditMode = 0;
					break;
				case SeOnGameResult::Wait:
					more = 1;
					break;
				}
				if (m_gameStopAttempts >= g_SeApp_GameStopTimeout)
				{
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 2155);
					SlDebugPrintf(SlDebugLevel_Error, "Game Stop Failure (timeout)");
					more = 0;
				}
			}
		}
		break;
	case SeAppState_Close:
		m_gameStopAttempts = 0;
		CloseApplication();
		SetAppState(SeAppState_Closing);
		more = 1;
		break;
	case SeAppState_Suspended:
		SetAppState(SeAppState_Resumed);
		more = 1;
		break;
	case SeAppState_Inactive:
		SwitchToThread();
		more = 1;
		break;
	case SeAppState_Resumed:
	case SeAppState_Idle:
		more = 1;
		break;
	case SeAppState_Quit:
		if (OnTerminateUpdate() == 0)
		{
			Sleep(20);
			more = 1;
		}
		else
		{
			SlDebugPrintfNoLevel("SeApp: About to call ExitPlatform()\n");
			// not in the original game: the platform's exit aborts the process, so the self-test log and the
			// profiles (SART_FRAME_PROFILE, SART_RENDER_PROBE) are written and closed here
			SeSelfTest_Close();
			more = ExitPlatform();
		}
		break;
	}
	if (m_state == SeAppState_Close)
	{
		GameStop(1);
		CloseApplication();
		SetAppState(SeAppState_Closing);
	}
	return more;
}

void SeApp::ExecuteFinish()
{
	SeMemoryManager::ValidateHeaps();
	SlDebugPrintfNoLevel(kRule2);
	SlDebugPrintfNoLevel(" SumoEngine... Closing Application...\n");
	SlDebugPrintfNoLevel(kRule2);
	m_nodeList.FreeStorage();
	m_commandLine.Clear();
	SlDebugPrintfNoLevel(kRule2);
	SlDebugPrintfNoLevel(" SumoEngine... Closed Application... Ok\n");
	SlDebugPrintfNoLevel(kRule2);
	AppFinish();
	SetUidName(0, 1);
	SlDebugPrintfNoLevel(kRule2);
	SlDebugPrintfNoLevel(" SumoEngine... Closed Successfully ... Exiting ...\n");
	SlDebugPrintfNoLevel(kRule2);
	SetAppState(SeAppState_Closed);
	SeSelfTest_Close();
	m_args.Clear();
	SeMemoryManager::Report();
}

SeApp::SeApp() : m_platform(this)
{
	m_refCount.Increment();
	m_appFlags = 0;
	SeApp::ms_pSingleton = this;
	m_appFlags &= 0xFFFFFFFB;
	m_pManagers = 0;
	m_state = SeAppState_Close;
	SeNodeBase::ms_SystemIsInEditMode = 0;
	m_derivationBits = 0;
	m_gameStopAttempts = 0;
	m_resumeEvent.Create();
}

// the singleton cleared; the members (platform, resume event, node list, limbo, callback lists,
// RTTI table, arguments, strings) are destroyed in turn
SeApp::~SeApp()
{
	SeApp::ms_pSingleton = 0;
}

// the command line split into arguments: words separated by spaces or tabs, a word opened by a
// double quote runs to the next one; the first word and every unquoted word with a '-' or '+'
// (which are dropped) start an argument, the other words are values of the last argument. Words
// are lower-cased, except the last one. The arguments found are printed.
int SeApp::ReadCommandLineArgs()
{
	SlDebugPrintfNoLevel("Command line is:%s\n", m_commandLine.AsChar());
	if (m_commandLine.m_pData != 0 && *m_commandLine.m_pData != 0)
	{
		SlStringT<char> word;
		bool quoted = false;
		bool isSwitch = false;
		const char* c = m_commandLine.AsChar();
		do
		{
			const char ch = *c;
			bool separator = false;
			if (ch != 0)
			{
				if (quoted)
				{
					if (ch == '"')
					{
						separator = true;
					}
					else
					{
						word.AppendChar(ch);
					}
				}
				else if (ch == ' ' || ch == '\t')
				{
					separator = true;
				}
				else if (ch == '"' && (word.m_pData == 0 || *word.m_pData == 0))
				{
					quoted = true;
					separator = true;
				}
				else if (ch == '-' || ch == '+')
				{
					isSwitch = true;
				}
				else
				{
					word.AppendChar(ch);
				}
				++c;
				if (!separator)
				{
					continue;
				}
			}
			if (word.m_pData != 0 && *word.m_pData != 0)
			{
				word.SetToLower();
				if (m_args.GetSize() == 0)
				{
					m_args.Add(SeAppCmdLineArg(word.AsChar()));
				}
				else if (!quoted && isSwitch)
				{
					m_args.Add(SeAppCmdLineArg(word.AsChar()));
				}
				else
				{
					m_args[m_args.GetSize() - 1].AddValue(word.AsChar());
				}
				word.Clear();
				quoted = false;
				isSwitch = false;
			}
		} while (*c != 0);
		if (word.m_pData != 0 && *word.m_pData != 0)
		{
			if (m_args.GetSize() == 0)
			{
				m_args.Add(SeAppCmdLineArg(word.AsChar()));
			}
			else if (!quoted && isSwitch)
			{
				m_args.Add(SeAppCmdLineArg(word.AsChar()));
			}
			else
			{
				m_args[m_args.GetSize() - 1].AddValue(word.AsChar());
			}
		}
	}
	if (m_args.GetSize() != 0)
	{
		SlDebugPrintfNoLevel("------------------\n");
		SlDebugPrintfNoLevel("Command Line Arguments:\n");
		SlDebugPrintfNoLevel("------------------\n");
		for (unsigned int i = 0; i < m_args.GetSize(); ++i)
		{
			SlDebugPrintfNoLevel("%02i: \"%s\"\n", i, m_args[i].m_name.AsChar());
			for (unsigned int j = 0; j < m_args[i].GetValueCount(); ++j)
			{
				SlDebugPrintfNoLevel("\t%02i: \"%s\"\n", j, m_args[i].GetValue(j).AsChar());
			}
		}
		SlDebugPrintfNoLevel("------------------\n");
	}
	return 1;
}

// the managers started: the file systems mounted, the RTTI objects created (in tool mode the
// categories of equal name share one string), every RTTI indexed and its derivation bits
// filled, the managers sorted and checked for clashing ids and names, then each one opened,
// given its runtime data and told the managers are initialised
int SeApp::OpenManagers()
{
	SlDebugPrintfNoLevel(" OpenManagers Pre.\n");
	SeMemoryManager::Report();
	SlFile::Init(g_SeSceneGraphCacheHeapAllocator);
	SlFileDevice device = SlFileDevice_Disk;
	SlFile_AddFileSystem(1, new SlFileSystemDefault(device));
	while (!SlFile_IsReady() && g_bExitGameRequestReceived == 0)
	{
		Sleep(10);
	}
	SlFile_SetFileSystemEnabledByName(1, "Default", true);
	SlRuntimeProjectConfigLoader::LoadProjectConfig();
	InitialiseRTTIObjects(1);
	InitialiseRTTIObjects(-1);
	if (m_settings.m_toolMode != 0)
	{
		typedef std::map<const char*, SE_RTTI*, SeAppNameLess> CategoryMap;
		CategoryMap categories;
		for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
		{
			const CategoryMap::iterator found = categories.find(rtti->m_pszCategory);
			if (found == categories.end())
			{
				categories[rtti->m_pszCategory] = rtti;
			}
			else
			{
				rtti->m_pszCategory = found->first;
			}
		}
	}
	int count = 0;
	for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
	{
		++count;
	}
	m_rttiByIndex.Reserve(count);
	for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
	{
		rtti->SetRTTIIndex(m_rttiByIndex.GetSize());
		if (rtti->m_isDuplicateName == 0)
		{
			rtti->RegisterNodes();
		}
		m_rttiByIndex.Add(rtti);
	}
	// bit (i * count + j) is set when RTTI j derives from RTTI i
	const int total = m_rttiByIndex.GetSize();
	const int size = (total * total + 7) / 8;
	unsigned char* const bits = new (4) unsigned char[size];
	memset(bits, 0, size);
	for (int i = 0; i < total; ++i)
	{
		const SE_RTTI* const base = m_rttiByIndex[i];
		for (int j = 0; j < total; ++j)
		{
			for (const SE_RTTI* rtti = m_rttiByIndex[j]; rtti != 0; rtti = rtti->m_pParent)
			{
				if (rtti->m_classId == base->m_classId)
				{
					const int bit = i * total + j;
					bits[bit >> 3] |= static_cast<unsigned char>(1 << (bit & 7));
					break;
				}
			}
		}
	}
	m_derivationBits = bits;
	SortManagers();
	for (SeManagerBase* first = m_pManagers; first != 0; first = first->m_pNextManager)
	{
		for (unsigned int i = 0; i < first->m_rttiBlocks.GetSize(); ++i)
		{
			const unsigned int id = first->m_rttiBlocks[i]->m_classId;
			for (SeManagerBase* second = m_pManagers; second != 0; second = second->m_pNextManager)
			{
				for (unsigned int j = 0; j < second->m_rttiBlocks.GetSize(); ++j)
				{
					if (second->m_rttiBlocks[j]->m_classId == id && (second != first || j != i))
					{
						SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 935);
						const char* const type = second->m_rttiBlocks[j]->m_pName;
						SlDebugPrintf(SlDebugLevel_Fatal, "SeApp::OpenManagers: Object Id Clash Object Type:%s\n Id In Use by Manager:%s And Manager:%s\nId Is \nName: \"%s\" Id:%x",
							type, second->GetName(),
							first->GetName(), type, id);
					}
				}
			}
		}
	}
	for (SeManagerBase* first = m_pManagers; first != 0; first = first->m_pNextManager)
	{
		for (SeManagerBase* second = m_pManagers; second != 0; second = second->m_pNextManager)
		{
			const SlStringT<char> firstName(first->GetName());
			const SlStringT<char> secondName(second->GetName());
			if (second != first && secondName == firstName)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 957);
				SlDebugPrintf(SlDebugLevel_Fatal, "SeApp::OpenManagers Manager name %s Id Already InUse.", firstName.AsChar());
			}
			const unsigned int secondId = second->GetClassId();
			const unsigned int firstId = first->GetClassId();
			if (second != first && secondId == firstId)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeApp.cpp", 969);
				SlDebugPrintf(SlDebugLevel_Fatal, "SeApp::OpenManagers: Manager Id Clash, Manager:%s And Manager:%s\n Both have Id Is:%x",
					second->GetName(),
					first->GetName(), firstId);
			}
		}
	}
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		SlStringT<char> text;
		SlStringT<char> version;
		text.Sprintf("Opening Manager: %s", manager->GetName());
		const float number = manager->m_version;
		version.Sprintf("Version:%2.2f    ", number);
		text += version;
		SlDebugPrintfNoLevel(text.AsChar());
		if (manager->OnOpen() == 0 && OnManagerOpenFailure(manager) == 0)
		{
			return 0;
		}
		SlDebugPrintfNoLevel("\tOk.\n");
		manager->::SeManagerBase::OnOpen();
	}
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		SlStringT<char> text;
		text.Sprintf("Creating Runtime Manager Data: %s...", manager->GetName());
		SlDebugPrintfNoLevel(text.AsChar());
		manager->OnCreateObjects();
		SlDebugPrintfNoLevel("\tOk.\n");
	}
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		manager->OnRendererFlush(SeManagerBase::kRendererFlush_Created);
	}
	for (SeManagerBase* manager = m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		manager->OnPostManagersInitialised();
	}
	for (SE_RTTI* rtti = SE_RTTI::GetFirstRTTI(); rtti != 0; rtti = rtti->GetNextRTTI())
	{
		rtti->RegisterSlResourceNodeHandler();
	}
	SlDebugPrintfNoLevel(" OpenManagers Post.\n");
	SeMemoryManager::Report();
	return 1;
}

// the engine banner, the command line arguments read, then the platform and the managers opened;
// a manager failure closes the platform again. True when all opened.
int SeApp::AppStart()
{
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(" Welcome to Sumo Engine Build Type:%s\n", g_SeApp_BuildType);
	SlDebugPrintfNoLevel(" \n");
	SlDebugPrintfNoLevel(" Engine Release:%d\n", g_SeEngine_Release);
	SlDebugPrintfNoLevel(" Engine Release Date:%s Time:%s\n", g_SeApp_BuildDate, g_SeApp_BuildTime);
	SlDebugPrintfNoLevel(" Architecture Version: %2.2f\n", static_cast<double>(g_SeEngine_ArchitectureVersion));
	SlDebugPrintfNoLevel(" Platform Version: %2.2f\n", 0.0);
	SlDebugPrintfNoLevel(" (c) Copyright Sumo Digital ATG A Division Of Foundation 9 Entertainment\n");
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(" Opening Platform...\n");
	SlDebugPrintfNoLevel(kRule4);
	ReadCommandLineArgs();
	m_platform.ProcessCommandLineArgs();
	if (OpenPlatform() != 1)
	{
		SlDebugPrintfNoLevel(kRule4);
		SlDebugPrintfNoLevel(" Failed to open platform: Returning SlFalse From AppStart ...\n");
		SlDebugPrintfNoLevel(kRule4);
		return 0;
	}
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(" Opening Platform OK.\n");
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(" Opening Managers...\n");
	SlDebugPrintfNoLevel(kRule4);
	if (OpenManagers() != 1)
	{
		SlDebugPrintfNoLevel(kRule4);
		SlDebugPrintfNoLevel(" Failed to open all Managers successfully Closing Platform...\n");
		SlDebugPrintfNoLevel(kRule4);
		ClosePlatform();
		SlDebugPrintfNoLevel(kRule4);
		SlDebugPrintfNoLevel(" Closed Platform Ok.\n");
		SlDebugPrintfNoLevel(kRule4);
		return 0;
	}
	SlDebugPrintfNoLevel(kRule4);
	SlDebugPrintfNoLevel(" Opening Managers OK.\n");
	SlDebugPrintfNoLevel(kRule4);
	return 1;
}

int SeApp::ExecuteStart()
{
	SeMemoryManager::CreateMemoryManager();
	m_appFlags |= 4;
	SeNodeBase::ms_SystemIsInEditMode = 1;
	if (AppStart() == 0)
	{
		SlDebugPrintfNoLevel(kRule2);
		SlDebugPrintfNoLevel(" SumoEngine... App Failed to Start..... Exiting....\n");
		SlDebugPrintfNoLevel(kRule2);
		return 0;
	}
	SlDebugPrintfNoLevel(kRule2);
	SlDebugPrintfNoLevel(" Opening User Application.\n");
	SlDebugPrintfNoLevel(" Application Name:%s \n", GetName());
	SlDebugPrintfNoLevel(kRule2);
	if (OpenApplication() != 1)
	{
		SlDebugPrintfNoLevel(kRule2);
		SlDebugPrintfNoLevel(" SumoEngine... Open Failed ..... Exiting....\n");
		SlDebugPrintfNoLevel(kRule2);
		return 0;
	}
	if (m_settings.m_toolMode == 1)
	{
		SetAppState(SeAppState_Running);
	}
	else
	{
		m_appFlags &= 0xFFFFFFFB;
		SeNodeBase::ms_SystemIsInEditMode = 0;
		m_platform.QueueWindowTitle();
		if (static_cast<int>(m_state) != SeAppState_Inactive)
		{
			SetAppState(SeAppState_Running);
		}
	}
	SlDebugPrintfNoLevel(kRule2);
	SlDebugPrintfNoLevel(" SumoEngine... Opened Successfully ..... Executing....\n");
	SlDebugPrintfNoLevel(kRule2);
	m_appFlags |= 1;
	SeClockManager::ms_pSE_RTTI_SINGLETON->ResetFrameLength();
	return 1;
}

// A file resource type (SeRegisteredFileResourceType) handles the resources of the extensions it is registered
// for; the base does nothing with them. The resource manager is one as well (its second base): once every
// manager is up it registers itself as the handler of ".empty" files.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeFile.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeWorkspace/Common/SeProject.h"

#include "SeResource/Common/SeResource.h"

#include "SeWorkspace/Common/SeWorkspace.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"

SeResourceManager* SeResourceManager::ms_pSE_RTTI_SINGLETON;         // 0x00E9A3AC

namespace
{
	const unsigned int kLoadFlag_Blocking = 1;

	// the handlers by the hash of their file extension
	typedef ::std::map<unsigned int, SeRegisteredFileResourceType*> FileHandlerMap;
}

SeRegisteredFileResourceType::~SeRegisteredFileResourceType()
{
}

// The file's handler run with the owner node of the load (a workspace, a project or a file) as the
// owner of everything created meanwhile. A definition already there (m_root) has its nodes resolved.
void SeResourceHandle::ProcessJob()
{
	JobAboutToStart();
	static const unsigned int s_workspaceId = FnvHashString("SeWorkspace");
	static const unsigned int s_projectId = FnvHashString("SeProject");
	static const unsigned int s_fileId = FnvHashString("SeFile");
	if (m_node.Get() != 0)
	{
		if (m_node->DerivesFrom(s_workspaceId) != 0)
		{
			SeNodeBase::SetOwnerWorkspace(static_cast<SeWorkspace*>(m_node.Get()));
		}
		if (m_node->DerivesFrom(s_projectId) != 0)
		{
			SeNodeBase::SetOwnerProject(static_cast<SeProject*>(m_node.Get()));
		}
		if (m_node->DerivesFrom(s_fileId) != 0)
		{
			SeNodeBase::SetOwnerFile(static_cast<SeFile*>(m_node.Get()));
		}
	}
	m_pResourceType->ResourceHandler(this);
	if (m_node.Get() != 0)
	{
		if (m_node->DerivesFrom(s_workspaceId) != 0)
		{
			SeNodeBase::SetOwnerWorkspace(0);
		}
		if (m_node->DerivesFrom(s_projectId) != 0)
		{
			SeNodeBase::SetOwnerProject(0);
		}
		if (m_node->DerivesFrom(s_fileId) != 0)
		{
			SeNodeBase::SetOwnerFile(0);
		}
	}
	if (m_root.Get() != 0)
	{
		SeNodeBase::ResolveNodes();
	}
	m_loaded = 1;
	JobComplete();
}

void SeRegisteredFileResourceType::ResourceHandler(SePtr<SeResourceHandle >)
{
}

// A new handle: no file name, nothing loaded, the "registered" semaphore ready (no units).
SeResourceHandle::SeResourceHandle()
{
	m_fileName = "";
	m_loaded = 0;
	m_loadFlags = 0;
	m_pResourceType = 0;
	m_registered.Create(0x7FFFFFFF, 0);
	m_priority = 2;
}

// lets the loaded root and the other node go before the definition node's own steps
int SeResourceHandle::OnScheduledForDeletion()
{
	m_root = 0;
	m_node = 0;
	return SeDefinitionNode::OnScheduledForDeletion();
}

// the members and the definition node's part
SeResourceHandle::~SeResourceHandle()
{
	// The empty function called here is left out; its name is unknown.
}

// The loading thread. Files handed to LoadResourceFile without the blocking flag wait in a queue
// for it, each processed in turn until the manager closes or the application quits.
void SeResourceManager::AddJob(SePtr<SeResourceHandle > job)
{
	const SlMutexLock lock(m_jobLock);
	m_jobs.PushBack(job);
	m_jobsReady.Signal();
}

SePtr<SeResourceHandle > SeResourceManager::PopJob()
{
	const SlMutexLock lock(m_jobLock);
	SePtr<SeResourceHandle > job;
	if (InterlockedExchangeAdd(&m_jobs.m_count, 0) != 0)
	{
		job = static_cast<SeResourceHandle*>(m_jobs.m_items[0]);
		m_jobs.RemoveAt(0, 0);
	}
	return job;
}

unsigned int SeResourceManager::Thread(void* data)
{
	SeResourceManager* const manager = static_cast<SeResourceManager*>(data);
	SlSimdMath::SlMatrixStack::InitMatrixStack(static_cast<SlSimdMath::SlMatrix4*>(SlGlobalMalloc(0x400, 0x10, 0, 0)), 0x10);
	while (manager->m_quit == 0 && SeApp::ms_pSingleton->m_state != SeApp::SeAppState_Quit)
	{
		manager->m_jobsReady.Wait();
		if (SeApp::ms_pSingleton->m_state != SeApp::SeAppState_Quit)
		{
			const SePtr<SeResourceHandle > job(manager->PopJob().Get());
			if (job.Get() != 0)
			{
				SlDebugPrintf(SlDebugLevel_Info, "Processing File: %s ...", job->m_fileName.AsChar());
				job->ProcessJob();
				SlDebugPrintf(SlDebugLevel_Info, "Processing File: %s <Done>!", job->m_fileName.AsChar());
			}
		}
	}
	manager->m_threadFinished.Signal();
	return 0;
}

SeResourceManager::SeResourceManager()
{
}

SE_RTTI* SeResourceManager::GetSE_RTTI() const  // 0x005628C0
{
	return &SeResourceManager::m_SE_RTTI;
}

SE_RTTI* SeResourceManager::GetSE_RTTIPtr() const
{
	return &SeResourceManager::m_SE_RTTI;
}

SeManagerBase* SeResourceManager::GetManager() const  // 0x005628D0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeResourceManager::GetManagerListVisible()  // 0x005628F0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeResourceManager::GetMetaFileSerialise() const  // 0x00562900
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeResourceManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00562910
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeResourceManager::~SeResourceManager()
{
}

// a file type someone registered for?
int SeResourceManager::CanHandle(const char* name)
{
	SlStringT<char> path(name);
	path.SetToLower();
	SlStringT<char> extension(path.GetFileExt());
	const unsigned int key = FnvHashString(extension.AsChar());
	return m_pFileHandlers->find(key) != m_pFileHandlers->end();
}

// The handle of a file. A definition already known by the file's name (here, in the workspace or
// project managers) needs no loading; otherwise the handler of its extension does the work, at
// once with the blocking flag, or on the loading thread.
SePtr<SeResourceHandle > SeResourceManager::LoadResourceFile(const char* name, unsigned int priority, unsigned int flags, SeResourceHandle* handle, SePtr<SeDefinitionNode > parent)
{
	SlStringT<char> path(name);
	if (CanHandle(name) == 0)
	{
		path.SetChopExtension();
	}
	path.SetToLower();
	SlStringT<char> fileName(path.GetFilename());
	if (fileName == "")
	{
		return SePtr<SeResourceHandle >();
	}
	SePtr<SeDefinitionNode > existing(FindDefinition(path.GetHash()).Get());
	if (existing.Get() != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeResource.cpp", 0xD9);
		SlDebugPrintf(SlDebugLevel_Warning, " Already have File:%s Loaded! <Request ignored>", path.AsChar());
	}
	const unsigned int hash = FnvHashString(path.AsChar());
	if (existing.Get() == 0)
	{
		SeManagerBase* manager = SeApp::ms_pSingleton->FindManager("SeWorkspaceManager");
		if (manager != 0)
		{
			existing = manager->FindDefinition(hash);
		}
		if (existing.Get() == 0)
		{
			manager = SeApp::ms_pSingleton->FindManager("SeProjectManager");
			if (manager != 0)
			{
				existing = manager->FindDefinition(hash);
			}
		}
	}
	SeRegisteredFileResourceType* type = 0;
	if (existing.Get() == 0)
	{
		SlStringT<char> copy(path);
		SlStringT<char> extension(copy.GetFileExt());
		if (extension == "")
		{
			extension = "empty";
		}
		const unsigned int key = extension.GetHash();
		const FileHandlerMap::iterator found = m_pFileHandlers->find(key);
		if (found == m_pFileHandlers->end())
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeResource.cpp", 0x100);
			SlDebugPrintf(SlDebugLevel_Fatal, "LoadResourceFile: There is no resource handler capable of loading the file type: %s on file:%s < Load request cancelled >", extension.AsChar(), name);
			return SePtr<SeResourceHandle >();
		}
		type = found->second;
	}
	SePtr<SeResourceHandle > job(handle);
	if (job.Get() == 0)
	{
		job = new SeResourceHandle;
	}
	job->m_fileName = path;
	job->m_priority = static_cast<int>(priority);
	job->m_node = SePtr<SeNodeBase>(parent);
	job->m_loadFlags = flags;
	job->m_pResourceType = type;
	if (existing.Get() != 0)
	{
		job->m_root = SePtr<SeNodeBase>(existing);
		job->m_loaded = 1;
		existing->RegisterWithOwner();
	}
	else if ((flags & kLoadFlag_Blocking) != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "<Blocking>Processing File: %s ...", job->m_fileName.AsChar());
		job->ProcessJob();
		SlDebugPrintf(SlDebugLevel_Info, "<Blocking>Processing File: %s ... <Done>", job->m_fileName.AsChar());
	}
	else
	{
		AddJob(job);
	}
	return job;
}

// the handler of a file extension (".xyz": the text after the last dot is what counts)
void SeResourceManager::RegisterResourceTypeHandler(const char* extension, SeRegisteredFileResourceType* handler)
{
	SeResourceManager* const manager = ms_pSE_RTTI_SINGLETON;
	SlStringT<char> lowered(extension);
	lowered.SetToLower();
	SlStringT<char> ending(lowered.GetFileExt());
	manager->m_pFileHandlers->insert(FileHandlerMap::value_type(ending.GetHash(), handler));
}

void SeResourceManager::OnPostManagersInitialised()
{
	RegisterResourceTypeHandler(".empty", this);
}

// the thread starts with an empty queue (the platform's thread defaults are adjusted here: an
// empty function on the PC)
int SeResourceManager::OnOpen()
{
	m_pFileHandlers = new FileHandlerMap;
	m_jobsReady.Create(0x7FFFFFFF, 0);
	m_threadFinished.Create(1, 0);
	m_quit = 0;
	SlThreadCreationParams creation = { &SeResourceManager::Thread, this, 0, "SeResourceManager", -99999, 0x80000000 };
	AdjustThreadParams(creation);
	m_thread.Start(creation);
	return 1;
}

// the thread told to quit and waited for, then the handlers' map (its destructor inlined)
void SeResourceManager::OnClose()
{
	m_quit = 1;
	m_jobsReady.Signal();
	m_threadFinished.Wait();
	m_thread.Wait(-1);
	delete m_pFileHandlers;
}

void SeResourceManager::OnDeleteObjects()
{
}

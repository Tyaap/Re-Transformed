#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeManagedNode.h"
#include "SeManagerBase.h"
#include "SeMessageManagerTypes.h"
#include "SeNodeBase.inl"
#include "SlCore/Common/SlStringT.h"
#include <string.h>
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

// The base of the scene graph managers: the definitions and the instances are kept in two sets
// (std::map trees: the definitions under the lock, the instances under their own lock; a tree has its head node and
// its size; head nodes point at themselves when empty). A buffer of the manager's (not freed when its flag word has
// 0x20000) and two counts.
// The maps are std::map<unsigned int, SeManagedNode*> (RegisterManagedNode takes std::map<unsigned int, SeManagedNode*>*);
// their std::_Tree bodies are library instantiations.
// The lookups. By hash: the definition or instance map is searched under its lock (std::map::find). By name: the FNV-1a
// hash of the name, looked up through the virtual hash lookups FindDefinition(unsigned int) and FindInstance(unsigned
// int); a derived manager may replace them. FindNodeByName tries the definitions, then the instances, as asked. By short
// name: the part of an instance's name between its first '.' and its last '[' compared ignoring case; by partial name:
// the first instance whose name contains the text and that is live (not flagged 0x1000, its count non-zero). By tag
// ("NoTag" when unset): every live node whose tag equals (or, for the prefix form, starts with) the text, ignoring case,
// into the caller's pointer array (its count, capacity, flags and storage; emptied first and grown); the count is returned.

class SeMenu;

namespace
{
	const unsigned int kFlag_BufferNotOwned = 0x20000;

	const unsigned int kOpenFlag_Open = 0x40;

	const unsigned int kManagerOption_RemoveNodes = 0x40;

	const char* const kDumpBanner = "*********************************************************************************************\n";
}

// Opening makes the two node maps (std::map<unsigned int, SeManagedNode*>, 0x10 bytes each) once (flag
// 0x40 marks the manager open); closing deletes them under their locks, clears the name and the flag.

// Registration. A managed node goes into the definition map when it derives from the definition class
// (the node's DerivesFrom against the class id) or into the instance map for the instance class, each
// under its lock with its walk counter raised; anything else is only tested against the other class id
// and refused (0). Adding inserts (uid, node) into the map -- the node is flagged 0x80000000 when the map
// holds it -- and reports a duplicate uid (the same node twice, or a different node of the same name) on
// the debug output with this file's line (0xBB / 0xB5); the node is told (OnRegistered). Removing (only
// while the manager is open, flag 0x40 of its flags) erases the uid's range, clears 0x80000000 and tells
// the node (OnUnregistered). Both return the node's reference count. The std::_Tree bodies (node buy,
// insert, equal range, range erase) are library instantiations.
unsigned int g_SeDefinitionNode_ClassId = FnvHashString("SeDefinitionNode");                                     // 0x00BC3E2C
unsigned int g_SeInstanceNode_ClassId = FnvHashString("SeInstanceNode");                                       // 0x00BC3E30

unsigned int g_SeManagedNode_OtherClassId = FnvHashString("SeManagerBase");                                   // 0x00BC3E34

// zero-initialised data of this file (formerly mirrored from the executable)
SeManagerBase* SeManagerBase::ms_pSE_RTTI_SINGLETON;                  // 0x00E9A35C

// The class's editor settings: listed under "Core", not shown in the editor.

void SeManagerBase::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Core";
	m_SE_RTTI.m_classShowInEditor = 0;
}

SeManagerBase::SeManagerBase()
{
	m_version = 0.0f;
	m_definitionWalks = 0;
	m_instanceWalks = 0;
	m_pNobody = "Nobody";
	m_iPriority = 0;
	m_openFlags = 0;
	m_pNextManager = 0;
	m_pDefinitions = 0;
	m_pInstances = 0;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
}

SE_RTTI* SeManagerBase::GetSE_RTTI() const  // 0x00509970
{
	return &SeManagerBase::m_SE_RTTI;
}

SE_RTTI* SeManagerBase::GetSE_RTTIPtr() const
{
	return &SeManagerBase::m_SE_RTTI;
}

SeManagerBase* SeManagerBase::GetManager() const  // 0x00509980
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeManagerBase::GetManagerListVisible()  // 0x005099A0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeManagerBase::GetMetaFileSerialise() const  // 0x005099B0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeManagerBase::SetMetaFileSerialise(unsigned int serialise)  // 0x005099C0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeManagerBase::OnCreatedObjectFromFile()
{
	return 1;
}

void SeManagerBase::OnEndUpdate()
{
}

void SeManagerBase::OnPostManagersInitialised()
{
}

void SeManagerBase::OnUpdate()
{
}

// 0x004019F0: forwards to SeNodeBase::OnMessage (0x00501220)
void SeManagerBase::OnMessage(SeMessageBase* message)
{
	this->::SeNodeBase::OnMessage(message);
}

// the members go: the RTTI blocks, the locks and the node types (owning arrays delete their items)
SeManagerBase::~SeManagerBase()
{
}

SePtr<SeManagedNode > SeManagerBase::FindNodeByName(unsigned int hash, unsigned int definitions, unsigned int instances)
{
	if (definitions != 0)
	{
		const SePtr<SeManagedNode > node = FindDefinition(hash);
		if (node.Get() != 0)
		{
			return node;
		}
	}
	if (instances != 0)
	{
		const SePtr<SeManagedNode > node = FindInstance(hash);
		if (node.Get() != 0)
		{
			return node;
		}
	}
	return SePtr<SeManagedNode >();
}

SePtr<SeDefinitionNode> SeManagerBase::FindDefinition(const char* name) const
{
	if (name == 0)
	{
		return SePtr<SeDefinitionNode >();
	}
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = name; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	const SePtr<SeDefinitionNode > found = FindDefinition(hash);
	return found;
}

SePtr<SeDefinitionNode> SeManagerBase::FindDefinition(const SlStringT<char>& name) const
{
	if (name.AsChar() == 0)
	{
		return SePtr<SeDefinitionNode >();
	}
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = name.AsChar(); *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	const SePtr<SeDefinitionNode > found = FindDefinition(hash);
	return found;
}

SePtr<SeInstanceNode> SeManagerBase::FindInstance(const char* name) const
{
	if (name == 0)
	{
		return SePtr<SeInstanceNode >();
	}
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = name; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	const SePtr<SeInstanceNode > found = FindInstance(hash);
	return found;
}

SePtr<SeDefinitionNode > SeManagerBase::FindDefinition(unsigned int hash) const
{
	m_definitionLock.Lock();
	const SeManagedNodeMap::const_iterator found = m_pDefinitions->find(hash);
	const SePtr<SeDefinitionNode > node(static_cast<SeDefinitionNode*>(found != m_pDefinitions->end() ? found->second : 0));
	m_definitionLock.Unlock();
	return node;
}

SePtr<SeInstanceNode > SeManagerBase::FindInstance(unsigned int hash) const
{
	m_instanceLock.Lock();
	const SeManagedNodeMap::const_iterator found = m_pInstances->find(hash);
	const SePtr<SeInstanceNode > node(static_cast<SeInstanceNode*>(found != m_pInstances->end() ? found->second : 0));
	m_instanceLock.Unlock();
	return node;
}

unsigned int SeManagerBase::FindDefinitionsByTag(const char* tag, Se_TPointerArray<SeManagedNode >& found) const
{
	if (tag == 0)
	{
		return 0;
	}
	found.FreeStorage();
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
	{
		SeManagedNode* const value = it->second;
		const char* nodeTag = value->m_pTag;
		if (nodeTag == 0)
		{
			nodeTag = "NoTag";
		}
		const int different = _stricmp(nodeTag, tag);
		if (different == 0 && (value->m_nodeFlags & SeNodeBaseFlag_InLimbo) == 0 && value->m_refCount.Get() != 0)
		{
			found.Add(value);
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	return found.GetSize();
}

SePtr<SeInstanceNode > SeManagerBase::FindInstanceByShortName(const char* shortName) const
{
	const SlMutexLock lock(m_instanceLock);
	SeManagedNodeMap::const_iterator it = m_pInstances->begin();
	while (it != m_pInstances->end())
	{
		const SlStringT<char> name(it->second->GetName());
		const int start = name.FindFirst('.') + 1;
		const int end = name.FindLast('[') - 1;
		if (name.CompareCaseInsensitive(shortName, start, end - start + 1))
		{
			return SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(it->second));
		}
		++it;
	}
	return SePtr<SeInstanceNode >();
}

SePtr<SeInstanceNode > SeManagerBase::FindInstanceByPartialName(const char* text, unsigned int) const
{
	const SlMutexLock lock(m_instanceLock);
	SeManagedNodeMap::const_iterator it = m_pInstances->begin();
	while (it != m_pInstances->end())
	{
		const SlStringT<char> name(it->second->GetName());
		if (name.FindFirst(text) != -1 && (it->second->m_nodeFlags & SeNodeBaseFlag_InLimbo) == 0 && it->second->m_refCount.Get() != 0)
		{
			return SePtr<SeInstanceNode >(static_cast<SeInstanceNode*>(it->second));
		}
		++it;
	}
	return SePtr<SeInstanceNode >();
}

unsigned int SeManagerBase::FindInstancesByTag(const char* tag, Se_TPointerArray<SeManagedNode >& found) const
{
	if (tag == 0)
	{
		return 0;
	}
	found.FreeStorage();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
	{
		SeManagedNode* const value = it->second;
		const char* nodeTag = value->m_pTag;
		if (nodeTag == 0)
		{
			nodeTag = "NoTag";
		}
		const int different = _stricmp(nodeTag, tag);
		if (different == 0 && (value->m_nodeFlags & SeNodeBaseFlag_InLimbo) == 0 && value->m_refCount.Get() != 0)
		{
			found.Add(value);
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return found.GetSize();
}

unsigned int SeManagerBase::FindInstancesByTagPrefix(const char* prefix, Se_TPointerArray<SeManagedNode >& found) const
{
	if (prefix == 0)
	{
		return 0;
	}
	found.FreeStorage();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
	{
		SeManagedNode* const value = it->second;
		const char* nodeTag = value->m_pTag;
		if (nodeTag == 0)
		{
			nodeTag = "NoTag";
		}
		const int different = _strnicmp(nodeTag, prefix, strlen(prefix));
		if (different == 0 && (value->m_nodeFlags & SeNodeBaseFlag_InLimbo) == 0 && value->m_refCount.Get() != 0)
		{
			found.Add(value);
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return found.GetSize();
}

// the instances, then the definitions
void SeManagerBase::Empty()
{
	{
		const SlMutexLock lock(m_instanceLock);
		m_pInstances->clear();
	}
	{
		const SlMutexLock lock(m_definitionLock);
		m_pDefinitions->clear();
	}
}

int SeManagerBase::OnReset()
{
	int result = 1;
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result &= it->second->OnReset();
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result &= it->second->OnReset();
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return result;
}

SeOnGameResult SeManagerBase::OnGameStart(unsigned int type)
{
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result.m_flags |= it->second->OnGameStart(type).m_flags;
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result.m_flags |= it->second->OnGameStart(type).m_flags;
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return result;
}

SeOnGameResult SeManagerBase::OnGameStop(unsigned int type)
{
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	m_definitionLock.Lock();
	++m_definitionWalks;
	for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result.m_flags |= it->second->OnGameStop(type).m_flags;
			// (when the flags are set) The empty function called here is left out; its name is unknown.
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
	{
		if ((it->second->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			result.m_flags |= it->second->OnGameStop(type).m_flags;
			// (when the flags are set) The empty function called here is left out; its name is unknown.
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return result;
}

// OnDump: with both maps locked (and their walk counters raised), a debug listing of the manager's
// definitions and instances (address, name, class name from the node's RTTI, and reference count), framed
// by banner lines when there is anything to list. OnRefCheck walks both maps under the same locks; its
// per node check is compiled out of this build. Both return 1.
int SeManagerBase::OnDump()
{
	m_definitionLock.Lock();
	++m_definitionWalks;
	m_instanceLock.Lock();
	++m_instanceWalks;
	int definitions = 0;
	int instances = 0;
	bool listed;
	m_instanceLock.Lock();
	listed = m_pInstances->begin() != m_pInstances->end();
	m_instanceLock.Unlock();
	if (!listed)
	{
		m_definitionLock.Lock();
		listed = m_pDefinitions->begin() != m_pDefinitions->end();
		m_definitionLock.Unlock();
	}
	if (listed)
	{
		SlDebugPrintfNoLevel(kDumpBanner);
		SlDebugPrintfNoLevel("Dumping Node list for manager: %s\n", GetName());
		SlDebugPrintfNoLevel(kDumpBanner);
	}
	bool any;
	m_definitionLock.Lock();
	any = m_pDefinitions->begin() != m_pDefinitions->end();
	m_definitionLock.Unlock();
	if (any)
	{
		SlDebugPrintfNoLevel(kDumpBanner);
		SlDebugPrintfNoLevel(" Definitions : (%d) -\n", m_pDefinitions->size());
		for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
		{
			SeManagedNode* const value = it->second;
			SlDebugPrintfNoLevel("\t  node Address   :  0x%p\n", value);
			SlDebugPrintfNoLevel("\t  node name      :  \"%s\"\n", value->GetName());
			const SE_RTTI* const rtti = value->GetSE_RTTI();
			SlDebugPrintfNoLevel("\t  node class name:  \"%s\"\n", rtti->m_pName);
			SlDebugPrintfNoLevel("\t  node ref count : %d\n", value->m_refCount.Get());
			++definitions;
		}
	}
	m_instanceLock.Lock();
	any = m_pInstances->begin() != m_pInstances->end();
	m_instanceLock.Unlock();
	if (any)
	{
		SlDebugPrintfNoLevel(kDumpBanner);
		SlDebugPrintfNoLevel(" Instances :(%d) -\n", m_pInstances->size());
		for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
		{
			SeManagedNode* const value = it->second;
			SlDebugPrintfNoLevel("\t  node Address   :  0x%p\n", value);
			SlDebugPrintfNoLevel("\t  node name      :  \"%s\"\n", value->GetName());
			const SE_RTTI* const rtti = value->GetSE_RTTI();
			SlDebugPrintfNoLevel("\t  node class name:  \"%s\"\n", rtti->m_pName);
			SlDebugPrintfNoLevel("\t  node ref count : %d\n", value->m_refCount.Get());
			++instances;
		}
	}
	m_instanceLock.Lock();
	listed = m_pInstances->begin() != m_pInstances->end();
	m_instanceLock.Unlock();
	if (!listed)
	{
		m_definitionLock.Lock();
		listed = m_pDefinitions->begin() != m_pDefinitions->end();
		m_definitionLock.Unlock();
	}
	if (listed)
	{
		SlDebugPrintfNoLevel(kDumpBanner);
		SlDebugPrintfNoLevel("End of dump for manager: %s (Defs: %d Inst:%d)\n", GetName(), definitions, instances);
		SlDebugPrintfNoLevel(kDumpBanner);
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return 1;
}

int SeManagerBase::OnRefCheck()
{
	m_definitionLock.Lock();
	++m_definitionWalks;
	m_instanceLock.Lock();
	++m_instanceWalks;
	bool any;
	m_definitionLock.Lock();
	any = m_pDefinitions->begin() != m_pDefinitions->end();
	m_definitionLock.Unlock();
	if (any)
	{
		for (SeManagedNodeMap::const_iterator it = m_pDefinitions->begin(); it != m_pDefinitions->end(); ++it)
		{
		}
	}
	m_instanceLock.Lock();
	any = m_pInstances->begin() != m_pInstances->end();
	m_instanceLock.Unlock();
	if (any)
	{
		for (SeManagedNodeMap::const_iterator it = m_pInstances->begin(); it != m_pInstances->end(); ++it)
		{
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return 1;
}

void SeManagerBase::OnDeleteObjects()
{
	SE_RTTI** const buffer = m_rttiBlocks.m_ppItems;
	if (buffer != 0 && (m_rttiBlocks.m_flags & kFlag_BufferNotOwned) == 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(buffer, 1);
		m_rttiBlocks.m_ppItems = 0;
	}
	m_rttiBlocks.m_count = 0;
	m_rttiBlocks.m_capacity = 0;
	Empty();
}

int SeManagerBase::OnOpen()
{
	const unsigned int flags = m_openFlags;
	if ((flags & kOpenFlag_Open) == 0)
	{
		m_openFlags = flags | kOpenFlag_Open;
		if (m_pDefinitions == 0)
		{
			m_pDefinitions = new SeManagedNodeMap;
		}
		if (m_pInstances == 0)
		{
			m_pInstances = new SeManagedNodeMap;
		}
	}
	return 1;
}

void SeManagerBase::OnClose()
{
	{
		const SlMutexLock lock(m_definitionLock);
		if (m_pDefinitions != 0)
		{
			delete m_pDefinitions;
		}
		m_pDefinitions = 0;
	}
	{
		const SlMutexLock lock(m_instanceLock);
		if (m_pInstances != 0)
		{
			delete m_pInstances;
		}
		m_pInstances = 0;
	}
	SetUidName(0, 1);
	m_openFlags &= ~kOpenFlag_Open;
}

int SeManagerBase::RegisterManagedNode(SeManagedNode* node, SeManagedNodeMap* map)
{
	const ::std::pair<SeManagedNodeMap::iterator, bool> result = map->insert(SeManagedNodeMap::value_type(node->m_uid, node));
	if (result.first->second == node)
	{
		node->m_nodeFlags |= SeNodeBaseFlag_Registered;
	}
	if (!result.second)
	{
		const char* const managerName = GetName();
		const char* const nodeName = node->GetName();
		SlStringT<char> message;
		if (result.first->second == node)
		{
			message.Sprintf("The node '%s' already exists in manager '%s'. It is being added another time.", nodeName, managerName);
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeManagerBase.cpp", 0xBB);
		}
		else
		{
			message.Sprintf("A node is being added to manager '%s', but a different one already exists with the same name '%s'", managerName, nodeName);
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeManagerBase.cpp", 0xB5);
		}
		SlDebugPrintf(SlDebugLevel_Error, message.AsChar());
	}
	node->OnRegisterNode();
	return node->m_refCount.Get();
}

int SeManagerBase::UnRegisterManagedNode(SeManagedNode* node, SeManagedNodeMap* map)
{
	if ((m_openFlags & kManagerOption_RemoveNodes) == 0)
	{
		return node->m_refCount.Get();
	}
	const unsigned int uid = node->m_uid;
	map->erase(uid);
	node->m_nodeFlags &= ~SeNodeBaseFlag_Registered;
	node->OnUnRegisterNode();
	return node->m_refCount.Get();
}

int SeManagerBase::RegisterManagedNode(SeManagedNode* node)
{
	if (node->DerivesFrom(g_SeDefinitionNode_ClassId) != 0)
	{
		m_definitionLock.Lock();
		++m_definitionWalks;
		const int result = RegisterManagedNode(node, m_pDefinitions);
		--m_definitionWalks;
		m_definitionLock.Unlock();
		return result;
	}
	if (node->DerivesFrom(g_SeInstanceNode_ClassId) != 0)
	{
		m_instanceLock.Lock();
		++m_instanceWalks;
		const int result = RegisterManagedNode(node, m_pInstances);
		--m_instanceWalks;
		m_instanceLock.Unlock();
		return result;
	}
	node->DerivesFrom(g_SeManagedNode_OtherClassId);
	return 0;
}

int SeManagerBase::UnRegisterManagedNode(SeManagedNode* node)
{
	if (node->DerivesFrom(g_SeDefinitionNode_ClassId) != 0)
	{
		m_definitionLock.Lock();
		++m_definitionWalks;
		const int result = UnRegisterManagedNode(node, m_pDefinitions);
		--m_definitionWalks;
		m_definitionLock.Unlock();
		return result;
	}
	if (node->DerivesFrom(g_SeInstanceNode_ClassId) != 0)
	{
		m_instanceLock.Lock();
		++m_instanceWalks;
		const int result = UnRegisterManagedNode(node, m_pInstances);
		--m_instanceWalks;
		m_instanceLock.Unlock();
		return result;
	}
	node->DerivesFrom(g_SeManagedNode_OtherClassId);
	return 0;
}

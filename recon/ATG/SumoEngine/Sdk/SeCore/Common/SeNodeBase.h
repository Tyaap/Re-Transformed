#pragma once
#include "SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SeBaseClass.h"
#include <stddef.h>

class SlMutex;
class SlSceneLock;
class SE_RTTI;
class SeAttribute;
class SeDefinitionNode;
class SeExtraData;
class SeFile;
class SeManagerBase;
class SeMenu;
class SeMessageBase;
class SeProject;
class SeWorkspace;
class SlRenderContext;

// The bits of SeNodeBase::m_nodeFlags (the attribute "m_uiBaseFlags"). The names of bits 0-5, 7 and 28
// are the attribute names SeNodeBase::OnRegisterAttributes gives them; the others are guessed from their uses
// (bits 23 and 27 are only ever part of masks).
enum SeNodeBaseFlags
{
	SeNodeBaseFlag_Enabled = 0x1,                    // "Enabled"
	SeNodeBaseFlag_EnableRender = 0x2,               // "EnableRender"
	SeNodeBaseFlag_EnableUpdate = 0x4,               // "EnableUpdate"
	SeNodeBaseFlag_EnableRenderDebug = 0x8,          // "EnableRenderDebug"
	SeNodeBaseFlag_DisableThisRender = 0x10,         // "DisableThisRender"
	SeNodeBaseFlag_DisableThisUpdate = 0x20,         // "DisableThisUpdate"
	SeNodeBaseFlag_DisableThisRenderDebug = 0x40,    // guessed (the attribute names' pattern): one of the editor reset bits 0x27F
	SeNodeBaseFlag_FromFile = 0x80,                  // "FromFile": the name is a file name hash, the node is not deleted
	SeNodeBaseFlag_NoRenderCallback = 0x100,         // guessed: set by default, OnRender is not called while set
	SeNodeBaseFlag_Paused = 0x200,                   // guessed: the instance's time stands still
	SeNodeBaseFlag_Destroying = 0x400,               // guessed: set by the limbo just before OnDestroy
	SeNodeBaseFlag_Suspended = 0x800,                // guessed: no synchronised update, not cached by the windows; instances follow the definition
	SeNodeBaseFlag_InLimbo = 0x1000,                 // guessed: handed to the limbo
	SeNodeBaseFlag_NoUpdateCallback = 0x2000,        // guessed: set by default, OnUpdate is not called while set
	SeNodeBaseFlag_ReadyForDeletion = 0x4000,        // guessed: waiting in the limbo to be destroyed; the manager searches skip it
	SeNodeBaseFlag_InGraph = 0x8000,                 // guessed: in a scene graph, takes part in dirty tracking
	SeNodeBaseFlag_DontShow = 0x10000,               // guessed: set with DontSave on run-time scenes, never tested
	SeNodeBaseFlag_DontSave = 0x20000,               // guessed: set on nodes created at run time, never tested
	SeNodeBaseFlag_System = 0x40000,                 // guessed: the managers' own folders and scenes, not inherited by instances
	SeNodeBaseFlag_UpdateActive = 0x80000,           // guessed: the window cache called OnUpdateBegin
	SeNodeBaseFlag_RenderActive = 0x100000,          // guessed: the window cache called OnRenderBegin
	SeNodeBaseFlag_InUpdateCache = 0x200000,         // guessed
	SeNodeBaseFlag_InRenderCache = 0x400000,         // guessed
	SeNodeBaseFlag_ParentUnresolved = 0x1000000,     // guessed: GetParent returns the empty parent
	SeNodeBaseFlag_DefinitionUnresolved = 0x2000000, // guessed: GetDefinition returns the null definition
	SeNodeBaseFlag_OwnerDeleting = 0x4000000,        // guessed: its file / project / workspace is being deleted
	SeNodeBaseFlag_NeedsToBeResolved = 0x10000000,   // "NeedsToBeResolved"
	SeNodeBaseFlag_Transform = 0x20000000,           // guessed: an SeTransform
	SeNodeBaseFlag_ExcludeFromCache = 0x40000000,    // guessed: only in the windows' cache exclusion mask
	SeNodeBaseFlag_Registered = 0x80000000           // guessed: registered with its manager
};

// SeNodeBase::m_nodeFlags read bit by bit (the same bits as SeNodeBaseFlags, low bit first)
struct SeNodeBaseBits
{
	unsigned int m_enabled : 1;
	unsigned int m_enableRender : 1;
	unsigned int m_enableUpdate : 1;
	unsigned int m_enableRenderDebug : 1;
	unsigned int m_disableThisRender : 1;
	unsigned int m_disableThisUpdate : 1;
	unsigned int m_disableThisRenderDebug : 1;
	unsigned int m_fromFile : 1;
	unsigned int m_noRenderCallback : 1;
	unsigned int m_paused : 1;
	unsigned int m_destroying : 1;
	unsigned int m_suspended : 1;
	unsigned int m_inLimbo : 1;
	unsigned int m_noUpdateCallback : 1;
	unsigned int m_readyForDeletion : 1;
	unsigned int m_inGraph : 1;
	unsigned int m_dontShow : 1;
	unsigned int m_dontSave : 1;
	unsigned int m_system : 1;
	unsigned int m_updateActive : 1;
	unsigned int m_renderActive : 1;
	unsigned int m_inUpdateCache : 1;
	unsigned int m_inRenderCache : 1;
	unsigned int m_unknownBit23 : 1;
	unsigned int m_parentUnresolved : 1;
	unsigned int m_definitionUnresolved : 1;
	unsigned int m_ownerDeleting : 1;
	unsigned int m_unknownBit27 : 1;
	unsigned int m_needsToBeResolved : 1;
	unsigned int m_transform : 1;
	unsigned int m_excludeFromCache : 1;
	unsigned int m_registered : 1;
};

class SeNodeBase : public SeBaseClass
{
public:
	virtual ~SeNodeBase(); // 0x00500A20
	virtual void OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu); // 0x00503F70
	virtual unsigned int GetFileClassSize() const { return m_fileClassSize; } // 0x00707470
	virtual int IsANode() { return 1; } // 0x0052CCC0
	virtual char* GetClassName() const; // 0x0044AC50 inline (SeNodeBase.inl)
	virtual void OnSyncDataFromDefinition() {} // 0x0075B850
	virtual int OnCreate() { return 1; } // 0x0052CCC0
	virtual int OnCreateObjects() { return 1; } // 0x0052CCC0
	virtual int OnScheduledForDeletion() { return 1; } // 0x0052CCC0
	virtual void OnDelete(); // 0x00500A60
	virtual void OnInit() {} // 0x0075B850
	virtual void OnInitialise() {} // 0x0075B850
	// a node does nothing when the game starts or stops (no flags in the result)
	virtual SeOnGameResult OnGameStart(unsigned int)  // 0x00401570
	{
		SeOnGameResult result;
		result.m_flags = SeOnGameResult::Ok;
		return result;
	}
	virtual SeOnGameResult OnGameStop(unsigned int)  // 0x00401570
	{
		SeOnGameResult result;
		result.m_flags = SeOnGameResult::Ok;
		return result;
	}
	virtual int OnCommitCurrentTransformToInitialState() { return 1; } // 0x0052CCC0
	// the current flags become the initial ones, then the transform's
	virtual int OnCommitCurrentStateToInitialState() // 0x00401780
	{
		m_editFlags = m_nodeFlags & ~SeNodeBaseFlag_EnableRenderDebug;
		OnCommitCurrentTransformToInitialState();
		return 1;
	}
	virtual void OnRender() { ModifyNodeBaseFlags(SeNodeBaseFlag_NoRenderCallback, 0); } // 0x00401580
	virtual void OnUpdate() { ModifyNodeBaseFlags(SeNodeBaseFlag_NoUpdateCallback, 0); } // 0x004015C0
	// the flags the node was reset to: the edit (initial) state of the enable / disable / pause bits
	virtual int OnReset() // 0x00567E10
	{
		const unsigned int resetFlags = SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate
			| SeNodeBaseFlag_EnableRenderDebug | SeNodeBaseFlag_DisableThisRender | SeNodeBaseFlag_DisableThisUpdate
			| SeNodeBaseFlag_DisableThisRenderDebug | SeNodeBaseFlag_Paused;
		const unsigned int changed = (m_nodeFlags ^ m_editFlags) & resetFlags;
		ModifyNodeBaseFlags(m_editFlags& changed, changed);
		return 1;
	}
	virtual void OnPostUpdate() {} // 0x0075B850
	virtual void OnPreUpdate() {} // 0x0075B850
	virtual void OnRenderTask(SlRenderContext&, void*) {} // 0x0079C370
	virtual void OnTrigger() // 0x00401600
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
	}
	virtual void OnStopTrigger()  // 0x00401640
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	}
	virtual void OnStop() {} // 0x0075B850
	virtual void OnMessage(SeMessageBase* message); // 0x00501220
	virtual int OnSendingMessage(SeMessageBase*) { return 1; } // 0x006A7780
	virtual void OnDestroy(); // 0x00501170
	virtual void OnChildRemoveFromGraph(const SePtr<SeNodeBase>&) {} // 0x0068CB30
	virtual int Register(SeNodeBase*, unsigned int) { return 0; } // 0x005CF740
	virtual int UnRegister(SeNodeBase*, unsigned int) { return 0; } // 0x005CF740
	virtual int RegisterNode() { return 0; } // 0x0045FC10
	virtual int UnRegisterNode() { return 0; } // 0x0045FC10
	virtual void OnRegisterNode() {} // 0x0075B850
	virtual void OnUnRegisterNode() {} // 0x0075B850
	virtual void SetDefinitionPtr(SeDefinitionNode*) {} // 0x0068CB30
	virtual int OnPostLoadResolve(); // 0x0052CCC0
	virtual void OnRemoveFromProject() {} // 0x0075B850
	virtual void OnPreSerialise() {} // 0x0075B850
	virtual void OnSerialised() {} // 0x0075B850
	virtual void OnPreDeSerialise() {} // 0x0075B850
	virtual void OnDeSerialised() {} // 0x0075B850
	virtual int OnCreatedObjectFromFile(); // 0x00503F30
	virtual SE_RTTI* GetSE_RTTI() const { return &SeNodeBase::m_SE_RTTI; } // 0x00401670
	virtual SE_RTTI * GetSE_RTTIPtr() const { return &SeNodeBase::m_SE_RTTI; } // 0x00401670
	virtual SeManagerBase* GetManager() const; // 0x00401680 inline (SeNodeBase.inl)
	virtual int GetClassNameIdHash(); // 0x00402300 inline (SeNodeBase.inl)
	virtual const unsigned int& GetClassId(); // 0x00682C80 inline (SeNodeBase.inl)
	virtual int GetClassShowInEditor() const; // 0x005659B0 inline (SeNodeBase.inl)
	virtual int GetManagerListVisible(); // 0x004016A0 inline (SeNodeBase.inl)
	virtual int GetNodeNameIsAFilename() const; // 0x0054A640 inline (SeNodeBase.inl)
	virtual int DerivesFrom(const SE_RTTI&) const; // 0x004F0420 inline (SeApp.h: needs SeApp)
	virtual int DerivesFrom(const unsigned int& classId) const; // 0x00537130 inline (SeNodeBase.inl)
	virtual int DerivesFrom(const char* className) const; // 0x00675B70 inline (SeNodeBase.inl)
	virtual int IsA(const SE_RTTI& rtti) const; // 0x00459CC0 inline (SeNodeBase.inl)
	virtual unsigned int GetMetaFileSerialise() const; // 0x004016B0 inline (SeNodeBase.inl)
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x004016C0 inline (SeNodeBase.inl)

	static int ms_SystemIsInEditMode;  // 0x00BC3D04
	static SE_RTTI m_SE_RTTI;  // 0x00EAE9D8
	void ModifyNodeBaseFlags(unsigned int set, unsigned int clear);  // inline (SeCore/Common/SeNodeBase.inl)
	long Release();  // inline (SeCore/Common/SeNodeBase.inl)
	const char* GetShortName() const;  // inline (SeCore/Common/SeNodeBase.inl)
	const char *GetName() const { return m_pName != 0 ? m_pName : "NoName"; }
	const char *GetTag() const { return m_pTag != 0 ? m_pTag : "NoTag"; }

	// Guessed name: a PC-only hook after a node re-reads its definition (an empty function in the PC platform
	// code, called by OnMessage)
	static void SyncDataFromDefinitionPlatform();  // 0x0075B850 (folded empty body)
	static void SetOwnerFile(SeFile* file);  // 0x00500280
	static void SetOwnerProject(SeProject* project);  // 0x005002A0
	static void SetOwnerWorkspace(SeWorkspace* workspace);  // 0x005002C0
	void RegisterWithOwnerResource();  // 0x005002E0
	void SetUidName(const char* name, unsigned int reregister);  // 0x00500550
	void SetNameWithTimestampInternal(const char* name, unsigned int hash);  // 0x005006E0
	void SetTag(const char* tag);  // 0x00500880
	SeNodeBase();  // 0x005009B0
	void SetNameInternal(const char* name);  // 0x00500AD0
	static void AppendTimeStamp(SlStringT<char>& name);  // 0x00500BC0
	static void ClearResolveList();  // 0x00500350
	static void AddToResolveList(SeNodeBase* node);  // 0x00500D40
	static void RemoveFromResolveList(SeNodeBase* node);  // 0x00500E30
	static void ResolveNodes();  // 0x00500EE0
	void Resolve();  // 0x00501030
	void OnRefCount0();  // 0x005011A0
	// Not in the original (plain reads and writes): the flags changed in one step, the only way they may be written once
	// a node is made. While a file loads, the render thread registers its nodes and the main thread's cache rebuild flags
	// them; a write that came between the other's read and write was lost. A node that lost its registered flag stayed
	// in its manager's map when its file was unloaded, and the next search of the map crashed. ExchangeFlags returns
	// whether the flags were still "from"; the others change only the bits given.
	bool ExchangeFlags(unsigned int from, unsigned int to);
	void SetFlagBits(unsigned int bits);
	void ClearFlagBits(unsigned int bits);
	SeExtraData* GetExtraData(unsigned int hash, int create);  // 0x005013F0
	void AddExtraDataTail(SeExtraData* data);  // 0x005027A0
	SeExtraData* FindExtraData(unsigned int hash);  // 0x005027E0
	void RemoveAllExtraData();  // 0x00502810

	int m_unknown4; // +0x4
	unsigned int m_fileClassSize; // +0x8
	union
	{
		unsigned int m_nodeFlags; // +0xC
		SeNodeBaseBits m_nodeBits;
	};
	unsigned int m_editFlags; // +0x10
	unsigned int m_uid; // +0x14
	SlInterlockedS32 m_refCount; // +0x18
	SeWeakPtr<char> m_pName; // +0x1C
	SeWeakPtr<char> m_pTag; // +0x24
	SeWeakPtr<SeExtraData> m_pExtraData; // +0x2C
	unsigned int m_cacheIndex; // +0x34
	void* m_pOwner; // +0x38
	int m_unknown3C; // +0x3C
	static SlSceneLock s_NodesRequiringResolvingListMutex;  // 0x00BC3D08 (an SlMutex in the original)
};
static_assert(offsetof(SeNodeBase, m_refCount) == kSeNodeRefCountOffset, "SePtr counts references without the class");
// SeNodeBase.cpp: its free functions (SeNodeBase.inl calls it)
void SeNode_OnFlagsChanged(SeNodeBase* node, unsigned int oldFlags, unsigned int newFlags);  // 0x004016D0

#include "SeNodeBase.inl"
#include "SeCallback.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

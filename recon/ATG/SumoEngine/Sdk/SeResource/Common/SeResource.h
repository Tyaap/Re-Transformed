#pragma once
#include "SeCore/Common/SePtr.h"

class SeResourceHandle;

class SeRegisteredFileResourceType
{
public:
	virtual ~SeRegisteredFileResourceType(); // 0x00561C60
	virtual void ResourceHandler(SePtr<SeResourceHandle>); // 0x005620E0
};

#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SeResourceHandle : public SeDefinitionNode
{
public:
	// m_loadFlags. Guessed: the names.
	enum
	{
		kLoad_NoWait = 1,  // the render thread's registering is not waited for
		kLoad_NoFile = 2  // the file is not kept with the job
	};

	virtual ~SeResourceHandle(); // 0x00562340
	virtual int OnScheduledForDeletion() override; // 0x00562250
	virtual void ProcessJob(); // 0x00561CA0
	virtual void JobComplete() {} // 0x0075B850
	virtual void JobAboutToStart() {} // 0x0075B850

	void SignalRegistered();  // 0x005638C0

	SeResourceHandle();  // 0x00562100
	void WaitForRegistered();  // 0x00564940
	SePtr<SeNodeBase> GetRoot() const;  // 0x006FE2A0

	unsigned int m_loadFlags; // +0x80
	int m_loaded; // +0x84
	int m_priority; // +0x88
	SlStringT<char> m_fileName; // +0x8C
	SePtr<SeNodeBase> m_node; // +0xAC
	SePtr<SeNodeBase> m_root; // +0xB4
	SeRegisteredFileResourceType* m_pResourceType; // +0xBC
	SlSemaphoreSlow m_registered; // +0xC0
};

#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SlCore/Common/SlMutex.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeBinaryFile;
class SeDefinitionNode;
class SeMenu;

class SeResourceManager : public SeManagerBase, public SeRegisteredFileResourceType
{
public:
	virtual ~SeResourceManager(); // 0x00562BB0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005638A0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x005628C0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x005628C0
	virtual SeManagerBase* GetManager() const; // 0x005628D0
	virtual int GetManagerListVisible(); // 0x005628F0
	virtual unsigned int GetMetaFileSerialise() const; // 0x00562900
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x00562910
	virtual int OnOpen() override; // 0x00563610
	virtual void OnPostManagersInitialised() override; // 0x005635E0
	virtual void OnDeleteObjects() override; // 0x0075B850
	virtual void OnClose() override; // 0x00563760
	virtual SePtr<SeResourceHandle> LoadResourceFile(const char* name, unsigned int priority, unsigned int flags, SeResourceHandle* handle,
		SePtr<SeDefinitionNode> parent);  // 0x00562D50
	virtual int CanHandle(const char* name); // 0x00562BF0

	static int __stdcall LoadCpuFile(SePtr<SeBinaryFile>& file, SlStringT<char> name);  // 0x005649F0
	static int __stdcall LoadGpuFile(SePtr<SeBinaryFile>& file, SlStringT<char> name);  // 0x00564C20
	void AddJob(SePtr<SeResourceHandle> job);  // 0x00562380
	SePtr<SeResourceHandle> PopJob();  // 0x00562580
	virtual void ResourceHandler(SePtr<SeResourceHandle> job);  // 0x005652F0
	int LoadMuxFile(SePtr<SeBinaryFile>& file, SlStringT<char> name);  // 0x00564FA0
	static SeResourceManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3AC
	static SE_RTTI m_SE_RTTI;  // 0x00EB92A0
	void AdjustThreadParams(SlThreadCreationParams&);  // 0x0068CB30 (empty body)

	SeResourceManager();  // 0x00562800
	void RegisterResourceTypeHandler(const char* extension, SeRegisteredFileResourceType* handler);  // 0x00563480

	std::map<unsigned int, SeRegisteredFileResourceType*>* m_pFileHandlers; // +0xD4
	Se_TRefCountPtrArray<SeNodeBase> m_jobs; // +0xD8
	long m_unknownE4; // +0xE4
	SlMutex m_jobLock; // +0xE8
	SlThread_Platform m_thread; // +0x104
	int m_quit; // +0x11C
	SlSemaphoreSlow m_threadFinished; // +0x120
	SlSemaphoreSlow m_jobsReady; // +0x12C
	char m_unknown138[0x4];
};

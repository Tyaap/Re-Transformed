#pragma once
#include "SeCore/Common/SePtr.h"

class SeResourceHandle;

class SeRegisteredFileResourceType /* public  */
{
public:
    virtual ~SeRegisteredFileResourceType(); // 0x00561C60
    virtual void ResourceHandler(SePtr<SeResourceHandle >); // 0x005620E0

    // ~SeRegisteredFileResourceType();  // 0x00561C50
};

#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SeResourceHandle : public SeDefinitionNode
{
public:
    virtual ~SeResourceHandle(); // 0x00562340
    virtual int OnScheduledForDeletion() override; // 0x00562250
    virtual void ProcessJob(); // 0x00561CA0
    virtual void JobComplete() {} // 0x0075B850
    virtual void JobAboutToStart() {} // 0x0075B850

    void SignalRegistered();

    SeResourceHandle();  // 0x00562100
    // ~SeResourceHandle();  // 0x00562280
    // SignalRegistered();  // 0x005638C0
    void WaitForRegistered();  // 0x00564940
    SePtr<SeNodeBase > GetRoot() const;  // 0x006FE2A0

    unsigned int m_loadFlags; // +0x80
    int m_loaded; // +0x84
    int m_priority; // +0x88
    SlStringT<char> m_fileName; // +0x8C
    SePtr<SeNodeBase> m_node; // +0xAC
    SePtr<SeNodeBase> m_root; // +0xB4
    SeRegisteredFileResourceType * m_pResourceType; // +0xBC
    SlSemaphoreSlow m_registered; // +0xC0
};

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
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
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005628C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005628C0
    virtual SeManagerBase *GetManager() const; // 0x005628D0
    virtual int GetManagerListVisible(); // 0x005628F0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00562900
    virtual void SetMetaFileSerialise(unsigned int); // 0x00562910
    virtual int OnOpen() override; // 0x00563610
    virtual void OnPostManagersInitialised() override; // 0x005635E0
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x00563760
    virtual SePtr<SeResourceHandle > LoadResourceFile(const char*, unsigned int, unsigned int, SeResourceHandle*, SePtr<SeDefinitionNode >); // 0x00562D50
    virtual int CanHandle(const char*); // 0x00562BF0

    static int __stdcall LoadCpuFile(SePtr<SeBinaryFile> &, SlStringT<char>);
    static int __stdcall LoadGpuFile(SePtr<SeBinaryFile> &, SlStringT<char>);
    void AddJob(SePtr<SeResourceHandle >);
    SePtr<SeResourceHandle > PopJob();
    virtual void ResourceHandler(SePtr<SeResourceHandle >);
    int LoadMuxFile(SePtr<SeBinaryFile> &, SlStringT<char>);
    static SeResourceManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3AC
    static SE_RTTI m_SE_RTTI;  // 0x00EB92A0
    void AdjustThreadParams(SlThreadCreationParams&);  // 0x0068CB30 folded on PC (empty; OnOpen 0x00563610 calls it with this and the creation params)

    // AddJob(SePtr<SeResourceHandle>);  // 0x00562380
    // PopJob();  // 0x00562580
    static unsigned int Thread(void*);  // 0x00562640
    SeResourceManager();  // 0x00562800
    // ~SeResourceManager();  // 0x00562920
    void RegisterResourceTypeHandler(const char*, SeRegisteredFileResourceType*);  // 0x00563480
    // LoadCpuFile(SePtr<SeBinaryFile>&, SlStringT<char>);  // 0x005649F0
    // LoadGpuFile(SePtr<SeBinaryFile>&, SlStringT<char>);  // 0x00564C20
    // LoadMuxFile(SePtr<SeBinaryFile>&, SlStringT<char>);  // 0x00564FA0
    // ResourceHandler(SePtr<SeResourceHandle>);  // 0x005652F0

    ::std::map<unsigned int, SeRegisteredFileResourceType *> * m_pFileHandlers; // +0xD4
    Se_TRefCountPtrArray<SeNodeBase > m_jobs; // +0xD8
    long m_unknownE4; // +0xE4
    SlMutex m_jobLock; // +0xE8
    SlThread_Platform m_thread; // +0x104
    int m_quit; // +0x11C
    SlSemaphoreSlow m_threadFinished; // +0x120
    SlSemaphoreSlow m_jobsReady; // +0x12C
    char m_unknown138[0x4]; // up to the class size 0x13C
};

#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"
#include "SlFileDevice.h"
#include "SlFileAsyncJob.h"

class SlFileEventHandler;
class SlFileJobList;
class SlFileSystem;

class SlFileHandle /* public  */
{
public:
    // m_flags (the open flags) and the flags of a job (Read / Write / Seek / Close): one flag word
    // (Guessed: the names)
    enum
    {
        kFlag_Wait = 0x1,           // the call waits for its job
        kFlag_Unknown2 = 0x2,       // with read in some opens; what it does is not known
        kFlag_Read = 0x4,
        kFlag_Write = 0x8,
        kFlag_OwnsBuffer = 0x10,    // a job: its buffer is freed when it is cleaned up
        kFlag_Create = 0x20,        // open or create
        kFlag_CreateNew = 0x40,     // create; fails when the file exists
        kFlag_Silent = 0x80,        // a job: no event handler call
        kFlag_DeleteWhenDone = 0x100, // the handle is deleted when its jobs are done
        kFlag_NotifyCancelled = 0x200 // the event handler hears of cancelled jobs
    };

    // the result of the FileThread_ calls; kResult_Retry: not yet (the file thread postpones the job). Guessed: the
    // names
    enum
    {
        kResult_Ok = 0,
        kResult_Failed = 1,
        kResult_Retry = 2
    };

    virtual unsigned int GetSize() const = 0;
    virtual SlFileDevice GetDevice() const = 0;
    virtual const SlStringT<char> &GetPathAndFilename() const = 0;
    virtual bool FileThread_IsFileOpen() = 0;
    virtual unsigned int FileThread_Open() = 0;
    virtual unsigned int FileThread_Read(void *, unsigned int) = 0;
    virtual unsigned int FileThread_Write(const void *, unsigned int) = 0;
    virtual unsigned int FileThread_Seek(unsigned int) = 0;
    virtual unsigned int FileThread_Close() = 0;
    virtual ~SlFileHandle(); // 0x008F3524

    static void *operator new(unsigned int size);  // 0x00609500
    static void operator delete(void *memory);  // 0x00609520
    void SetJobPriority(unsigned int priority);  // 0x007BEDC0 (folded)
    int GetLastOperation();  // 0x008FF170 folded into CriMvEasyFileReaderMem::GetOpenStatus on PC
    int GetLastStatus();  // 0x0041A620 folded into CriMvEasyFileReaderMem::GetCloseStatus on PC
    unsigned int GetFlags();  // 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC
    void SetLastOperation(SlAsyncFileJob::SlAsyncFileJob_Op operation);  // 0x007388C0 folded into WeaponObject_Mine::SetWeaponObject on PC
    void SetLastStatus(int status);  // 0x007C6060 folded into RacerTransformService::SetServiceObject on PC
    void QueueJob(SlAsyncFileJob *job);  // no PC copy (in line in Open / Read / Write / Seek / Close)

    void SetEventHandler(SlFileEventHandler*);  // 0x00609450
    SlFileSystem* GetFileSystem();  // 0x00609460
    void SetFileSystem(SlFileSystem*);  // 0x00609470
    void CancelJobs(bool);  // 0x00609480
    unsigned int GetPositionInFile();  // 0x006094A0
    void SetPositionInFile(unsigned int);  // 0x006094B0
    SlFileEventHandler * GetEventHandler();  // 0x006094D0
    unsigned int GetNumJobs();  // 0x006094E0
    // operator new(unsigned int) static;  // 0x00609500
    // operator delete(void*) static;  // 0x00609520
    SlFileHandle();  // 0x00609540
    void WaitForJobs();  // 0x00609660 [file-fp]
    // ~SlFileHandle();  // 0x006096B0
    void RetireJob(SlAsyncFileJob*);  // 0x006098F0
    void Open(unsigned int);  // 0x006099F0
    void Read(void*, unsigned int, unsigned int, unsigned int, void*);  // 0x00609AA0
    void Write(void*, unsigned int, unsigned int, unsigned int, void*);  // 0x00609B90
    void Seek(unsigned int, unsigned int, void*);  // 0x00609C80 [callers2]
    void Close(unsigned int, void*);  // 0x00609D40

    SlMutex m_lock; // +0x4
    unsigned int m_flags; // +0x20
    unsigned int m_priority; // +0x24
    int m_lastOperation; // +0x28
    int m_lastStatus; // +0x2C
    SlFileJobList * m_pJobs; // +0x30
    SlFileEventHandler * m_pEventHandler; // +0x34
    unsigned int m_position; // +0x38
    SlFileSystem * m_pFileSystem; // +0x3C
};

SlAsyncFileJob* SlFileJobList_PopFront(SlFileJobList* list);            // 0x00609820
void SlFileJobList_PushBack(SlFileJobList* list, SlAsyncFileJob* job);  // 0x00609780

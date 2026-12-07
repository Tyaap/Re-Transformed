#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"
#include "SlFile/Common/SlFile.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"
#include <vector>

class ResourceDataBaseEntry;
class SlAsyncFileJob;
class SlFileHandle;
class SlRenderContext;

class SumoToolResourceLoadEvent : public SlFileEventHandler
{
public:
    virtual ~SumoToolResourceLoadEvent(); // 0x006FE6E0
    virtual void OnEvent(SlAsyncFileJob*) override; // 0x00817220

    void FreeBufferTask(SlRenderContext &context, void *data);  // 0x00816BA0
    void SetEntry(ResourceDataBaseEntry *entry);
    SumoToolResourceLoadEvent();
    bool StartLoad(bool async);
    const char *GetSumoToolLanguageExtension();  // in line at every PC site, no copy

    void MarkFileAsLoaded(SlRenderContext&, void*);  // 0x00816AE0
    // SetEntry(ResourceDataBaseEntry*);  // 0x00816B50
    // FreeBufferTask(SlRenderContext&, void*);  // 0x00816BA0
    void LinkSumoToolFile();  // 0x00816CA0
    // ~SumoToolResourceLoadEvent();  // 0x00817140
    // StartLoad(bool);  // 0x00817290
    void UnlinkSumoToolFile();  // 0x00817870

    ResourceDataBaseEntry * m_pEntry; // +0x4
    int m_stage; // +0x8
    SlStringT<char> m_path; // +0xC
    SlMutex m_lock; // +0x2C
    ::std::vector<SlFileHandle *> m_fileHandles; // +0x48
    int m_bundlePending; // +0x58
    char * m_pBundle; // +0x5C
    unsigned int m_bundleSize; // +0x60
    int m_pendingFiles; // +0x64
    int m_async; // +0x68
};

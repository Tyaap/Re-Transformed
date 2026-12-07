#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRefArray.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeResource/Common/SeBinaryFileJob.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeFile : public SeDefinitionNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA3090
    void OnDelete();  // 0x005638B0
    int OnScheduledForDeletion();  // 0x00563B40
    SeFile();  // 0x005641C0
    // GetSE_RTTI() const;  // 0x00564230
    // GetManager() const;  // 0x00564240
    // GetManagerListVisible();  // 0x00564260
    // GetMetaFileSerialise() const;  // 0x00564270
    // SetMetaFileSerialise(unsigned int);  // 0x00564280
    int Register(SeNodeBase*, unsigned int);  // 0x00564290
    ~SeFile();  // 0x005644D0
    // ~SeFile();  // 0x00564880
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00564900

    SeNodeRefArray m_definitions; // +0x80
    SeNodeRefArray m_instances; // +0x90
};

// Base class given by hand (docs/Overrides.csv).
class SeBinaryFile : public SeFile
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    static void DestroyBinfileResourcesRenderTask(SlRenderContext&, void*);
    virtual ~SeBinaryFile() {}  // slot 0: scalar deleting destructor 0x005648C0 (stores the vtable, then ~SeFile)
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00E9E828
    static void RegisterResourcesRenderTask(SlRenderContext&, void*);  // 0x00563910
    static void DoneRegisterResourcesRenderTask(SlRenderContext&, void*);  // 0x005639C0
    static void UnRegisterResourcesRenderTask(SlRenderContext&, void*);  // 0x00563A00
    static void DoneUnRegisterResourcesRenderTask(SlRenderContext&, void*);  // 0x00563A40
    void RegisterResources();  // 0x00563A50
    void UnRegisterResources();  // 0x00563A90
    void OnDelete();  // 0x005640F0
    int OnScheduledForDeletion();  // 0x00564140
    SeBinaryFile();  // 0x00564730
    // GetSE_RTTI() const;  // 0x00564820
    // GetManager() const;  // 0x00564830
    // GetManagerListVisible();  // 0x00564850
    // GetMetaFileSerialise() const;  // 0x00564860
    // SetMetaFileSerialise(unsigned int);  // 0x00564870
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00564920

    unsigned int m_deleteAttempts; // +0xA0
    SeBinaryFileJob * m_pJob; // +0xA4
};

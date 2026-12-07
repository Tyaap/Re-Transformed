#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRefArray.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeUtilsManager : public SeManagerBase
{
public:
    // Guessed: the names. The class message ids (kind SeMessageKind_Class) the render callbacks get: the display lists rendered, the render traversal done.
    enum { kRenderCallback_PostDisplayLists = 0x40, kRenderCallback_PostTraversal = 0x41 };
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    virtual void OnDeleteObjects() override {};  // slot 62, 0x0075B850 (folded: ret)
    virtual void OnClose() override {};  // slot 63, 0x0075B850 (folded: ret)
    static SeUtilsManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B4
    static SE_RTTI m_SE_RTTI;  // 0x00EBD528
    void AddCallback(SeNodeBase*);  // 0x0056BCD0
    void AddFrameCallback(SeNodeBase*);  // 0x0056DB00
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00577600
    int OnOpen();  // 0x00577610
    void OnPostManagersInitialised();  // 0x00577640
    SeUtilsManager();  // 0x00577860
    // GetSE_RTTI() const;  // 0x005778D0
    // GetManager() const;  // 0x005778E0
    // GetManagerListVisible();  // 0x00577900
    // GetMetaFileSerialise() const;  // 0x00577910
    // SetMetaFileSerialise(unsigned int);  // 0x00577920
    void OnPostOnRenderTraversal();  // 0x00577930
    void OnPostRenderDisplayLists();  // 0x00577BA0
    ~SeUtilsManager();  // 0x00577FD0
    // ~SeUtilsManager();  // 0x00578230

    SeNodeRefArray m_frameCallbacks; // +0xD0
    SeNodeRefArray m_callbacks; // +0xE0
};

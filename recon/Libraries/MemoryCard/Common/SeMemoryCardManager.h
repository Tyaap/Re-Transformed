#pragma once
#include "SeMemoryCardBuffer.h"
#include "Libraries/MemoryCard/PcDx9/SystemSaveGame_Platform.h"
#include "SeCore/Common/SeManagerBase.h"
class SoftResetInterface
{
public:
    virtual ~SoftResetInterface() {} // 0x0046D290
    virtual int SoftReset() = 0;
};

#include "Libraries/MemoryCard/Common/SaveDetail.h"

class SeMemoryCardBuffer;

class SE_RTTI;
class SeAttribute;
class SeMemoryCardSave;
class SeMenu;

// base SoftResetInterface at +0xD0
class SeMemoryCardManager : public SeManagerBase, public SoftResetInterface
{
public:
    // m_state (OnUpdate): idle (no load or save running), the auto load / save, the dialogs and commands.
    enum
    {
        kState_Idle,
        kState_Load,
        kState_Save,
        kState_SaveDialog,
        kState_LoadDialog,
        kState_LoadCommand,
        kState_SaveCommand,
        kState_Cancelled
    };

    virtual ~SeMemoryCardManager(); // 0x0046D420
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0046D470
    virtual void OnRender() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x0046D580
    virtual int OnReset() override; // 0x0046D810
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0046D2D0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0046D2D0
    virtual SeManagerBase * GetManager() const override; // 0x0046D2E0
    virtual int GetManagerListVisible() override; // 0x0046D300
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0046D310
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0046D320
    virtual int OnOpen() override; // 0x0046D480
    virtual int OnTerminate() override; // 0x0046D890

    virtual int SoftReset();
    static void UpdateIdle();
    unsigned int GetFreeSpaceRequiredKB();
    static SeMemoryCardManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A404
    static SE_RTTI m_SE_RTTI;  // 0x00EBA800

    SeMemoryCardManager();  // 0x0046D330
    void Initialise(SeMemoryCardSave*);  // 0x0046D6A0
    void StartAutoLoad();  // 0x0046D6D0
    void StartAutoSave();  // 0x0046D750 [callgraph2]
    void SetDialogResult(int);  // 0x0046D800
    void UpdateBusyTimer(float);  // 0x0046D850
    void ShowDialog(int, int);  // 0x0046D8C0
    void HideDialog(int);  // 0x0046D920
    void IssueCommand(unsigned int);  // 0x0046D940
    int GetErrorDialog();  // 0x0046D980 [const]
    static const char * GetSaveDetail();  // 0x0046DAB0
    // GetFreeSpaceRequiredKB();  // 0x0046DB30
    static void UpdateSaveFlow();  // 0x0046DC40
    static void UpdateLoadFlow();  // 0x0046E360

    SeMemoryCardShowMessageFn m_pShowMessage; // +0xD4
    SeMemoryCardHideMessageFn m_pHideMessage; // +0xD8
    void * m_pMessageUser; // +0xDC
    int m_state; // +0xE0
    int m_saveStep; // +0xE4
    int m_loadStep; // +0xE8
    float m_busyTime; // +0xEC
    int m_dialog; // +0xF0
    int m_dialogResult; // +0xF4
    SeMemoryCardSave * m_pSave; // +0xF8
    int m_terminating; // +0xFC
    char m_unknown100[0x4];
    SaveGameFileSystem m_fileSystem; // +0x104
};

void PrepareSaveBuffer(SeMemoryCardBuffer* buffer);                 // 0x0046DB60
unsigned int SaveBufferChecksum(const SeMemoryCardBuffer* buffer);  // 0x0046DBF0

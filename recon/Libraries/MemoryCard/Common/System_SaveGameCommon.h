#pragma once
#include "Libraries/MemoryCard/Common/SeMemoryCardBuffer.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/MemoryCard/Common/SaveDetail.h"
#include "Libraries/MemoryCard/Common/SaveGameErrorHashes.h"

class SeMemoryCardSave;

class SaveGameFileSystemCommon
{
public:
    // Guessed: the names. The result of the running command, in m_result.
    enum
    {
        kResult_None = 0,
        kResult_Busy = 1,
        kResult_Done = 2,
        kResult_Failed = 0xF0
    };

    // Guessed: the names. m_command: what Update runs (StartOperation opens the device and switches to
    // m_operation); each name follows its handler.
    enum
    {
        kState_Idle = 0,
        kState_StartOperation = 1,
        kState_Load = 2,
        kState_Save = 3,
        kState_Delete = 4,
        kState_SelectDeviceForce = 5,
        kState_SelectDevice = 6,
        kState_CheckSignin = 7,
        kState_Error = 9,
        kState_Format = 0xA,
        kState_Verify = 0xB,
        kState_WaitSaveFileExists = 0xC,
        kState_FreeUpSpace = 0xD,
        kState_Repair = 0xE,
        kState_CheckFreeSpace = 0xF,
        kState_DeleteSpaceFromSystemOS = 0x10,
        kState_WaitDeleteSpaceFromSystemOS = 0x11
    };

    virtual ~SaveGameFileSystemCommon() {} // 0x0046F1D0
    virtual void PlatformInitialise(); // 0x0075B850
    virtual int Update(); // 0x0046F370
    virtual bool IsDeviceReadOnly() { return false; } // 0x005D77E0
    virtual SlStringT<char> GetSaveDetail(SaveDetail) = 0;
    virtual unsigned int GetFreeSpaceRequiredKB() { return 0; } // 0x0045FC10
    virtual void RestoreProfile(); // 0x0046F740
    virtual bool GetLastWriteTime(bool) { return true; } // 0x0068D5E0
    virtual bool Command_CheckSaveFileExists() = 0;
    virtual int CheckFreeSpace() = 0;
    virtual void SetOpenDeviceMode(int) = 0;
    virtual void CloseDevice() = 0;
    virtual bool VerifySaveIsCurrent(int) = 0;
    virtual void SetDeviceDisconnected() = 0;
    virtual void ResetSystemState(); // 0x0046F350
    virtual void WaitForSaveFileExists() = 0;
    virtual bool SaveGame_OpenDevice() = 0;
    virtual bool SaveGame_SaveData() = 0;
    virtual void SaveGame_LoadData() = 0;
    virtual void SaveGame_CheckFreeSpace() {} // 0x0075B850
    virtual void DeleteSaveFile() = 0;
    virtual void SaveGame_DeleteFreeSpace() = 0;
    virtual void SaveGame_StateWaitForDeviceSelect(int) = 0;
    virtual int SaveGame_StateCheckSignin(); // 0x0046F730
    virtual unsigned int SaveGame_FormatCard(); // 0x0046EA50
    virtual unsigned int SaveGame_VerifySave() { return HASH_ERROR_OK; } // 0x0046EA50
    virtual void SaveGame_PowerLock() {} // 0x0075B850
    virtual void SaveGame_PowerUnlock() {} // 0x0075B850
    virtual void SaveGame_Repair() {} // 0x0075B850
    virtual void SaveGame_DeleteSpaceFromSystemOS() {} // 0x0075B850
    virtual void SaveGame_WaitForDeleteSpaceFromSystemOS() {} // 0x0075B850
    virtual void Command_ForceSelectMedia(); // 0x0046F710
    virtual bool Command_SelectMediaLoad(bool) = 0;
    virtual bool Command_SelectMediaSave(bool) = 0;
    virtual void Command_CheckUserSignIn(); // 0x0046EA60
    virtual void Command_CreateProfile(); // 0x0046F820
    virtual void Command_SaveProfile(); // 0x0046F8F0
    virtual void Command_LoadProfile(); // 0x0046FA80
    virtual void Command_DeleteProfile(); // 0x0046F960
    virtual void Command_DeleteFreeUpSpace(); // 0x0046FA20
    virtual void Command_VerifyProfileTime(); // 0x0046FB60
    virtual void Command_RecheckUserSignIn() {} // 0x0075B850
    virtual void Command_AsyncCheckFreeSpace(); // 0x0046FAF0
    virtual void Command_ExitGame() {} // 0x0075B850
    virtual int GetTotalSaveSize() { return 0; } // 0x0045FC10
    virtual const char * GetCardSlotName() { return 0; } // 0x0045FC10
    virtual bool HaveSeenCard() { return true; } // 0x005FE060
    virtual int GetFormatState() { return 0; } // 0x0045FC10
    virtual void SetSoftResetPadChecks(unsigned int value) { m_softResetPadChecks = value; } // 0x008B8730

    unsigned int VerifySaveFile(unsigned int);
    void SetErrorState(unsigned int, bool);  // was ReportFailure
    void ChangeState(unsigned int);  // no PC copy (in line at every call)
    void ChangeState(unsigned int, unsigned int, unsigned int);  // no PC copy
    void Command_Repair();
    void Command_CheckFreeSpace();
    SaveGameFileSystemCommon() : m_idle(1), m_haveSave(1), m_enabled(1), m_profileOk(0), m_userSignedIn(1), m_errorShown(0), m_unknownB(0), m_started(1), m_refreshSave(false), m_pendingOperation(0), m_lastError(0), m_unknown18(0), m_saveChecksum(-1), m_softResetPadChecks(0), m_result(kResult_None), m_command(0), m_previousCommand(0), m_operation(0), m_operationStep(0), m_pSaveBuffer(0) {}
    void SetSave(SeMemoryCardSave *save);

    // SetSave(SeMemoryCardSave*);  // 0x0046F210
    void FreeSaveBuffer();  // 0x0046F2B0
    // SetErrorState(unsigned int, bool);  // 0x0046F2F0
    void SetCmd(unsigned int);  // 0x0046F550 [const]
    // VerifySaveFile(unsigned int);  // 0x0046F750
    // Command_CheckFreeSpace();  // 0x0046F7A0
    // Command_Repair();  // 0x0046F9C0

    char m_idle; // +0x4
    char m_haveSave; // +0x5
    char m_enabled; // +0x6
    char m_unknown7; // +0x7
    char m_profileOk; // +0x8
    char m_userSignedIn; // +0x9
    char m_errorShown; // +0xA
    unsigned char m_unknownB; // +0xB
    char m_started; // +0xC
    bool m_refreshSave; // +0xD
    unsigned int m_pendingOperation; // +0x10
    unsigned int m_lastError; // +0x14
    int m_unknown18; // +0x18
    int m_saveChecksum; // +0x1C
    unsigned int m_softResetPadChecks; // +0x20
    int m_result; // +0x24
    int m_command; // +0x28
    int m_previousCommand; // +0x2C
    int m_operation; // +0x30
    int m_operationStep; // +0x34
    unsigned int m_message; // +0x38
    unsigned int m_messageTime; // +0x3C
    SeMemoryCardBuffer * m_pSaveBuffer; // +0x40
};

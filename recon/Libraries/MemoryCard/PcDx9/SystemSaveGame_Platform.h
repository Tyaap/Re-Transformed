#pragma once
#include "SlCore/Common/SlStringT.h"
#include "Libraries/MemoryCard/Common/System_SaveGameCommon.h"
#include "Libraries/MemoryCard/Common/SaveDetail.h"

class SaveGameFileSystem : public SaveGameFileSystemCommon
{
public:
    virtual SlStringT<char> GetSaveDetail(SaveDetail) override; // 0x0046EA70
    virtual bool Command_CheckSaveFileExists() override; // 0x0046F020
    virtual int CheckFreeSpace() override; // 0x0046EFB0
    virtual void SetOpenDeviceMode(int) override; // 0x0068CB30
    virtual void CloseDevice() override; // 0x0046F140
    virtual bool VerifySaveIsCurrent(int) { return true; } // 0x0068D5E0
    virtual void SetDeviceDisconnected() override; // 0x0046F110
    virtual void WaitForSaveFileExists() {} // 0x0075B850
    virtual bool SaveGame_OpenDevice() override; // 0x0046EB70
    virtual bool SaveGame_SaveData() override; // 0x0046EB90
    virtual void SaveGame_LoadData() override; // 0x0046ECF0
    virtual void DeleteSaveFile() override; // 0x0046EEA0
    virtual void SaveGame_DeleteFreeSpace() {} // 0x0075B850
    virtual void SaveGame_StateWaitForDeviceSelect(int) override; // 0x0046F100
    virtual bool Command_SelectMediaLoad(bool) override; // 0x0046F120
    virtual bool Command_SelectMediaSave(bool) override; // 0x0046F120
    virtual bool IsStorageAvailable() { return true; }  // guessed: no caller found

    SaveGameFileSystem() : m_deviceOpen(0) {}

    unsigned char m_deviceOpen; // +0x44
};

#pragma once

class SlFileHandle;

class SlAsyncFileJob
{
public:
    // the job states and operations (the Wii U types; their names from the Wii U GetStateName / GetOpName strings,
    // 0x10061F58 / 0x10061FF4 EUR; the enumerator spellings are guessed)
    enum SlAsyncFileJob_State
    {
        State_Invalid,
        State_Initialising,
        State_Queued,
        State_Processing,
        State_Done,
        State_Failed,
        State_Postponed,  // to be tried again (FileThread_Job_Postponed)
        State_Cancelled
    };
    enum SlAsyncFileJob_Op
    {
        Op_Invalid,
        Op_Open,
        Op_Close,
        Op_Read,
        Op_Write,
        Op_Seek,
        Op_Cancel
    };

    SlFileHandle * GetOwnerPtr();
    int GetState();  // 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC
    unsigned int GetJobCancelled();  // 0x00609E30 folded into SumoNet::NetMatch::GetErrorCode on PC
    unsigned int GetFlags();  // 0x00747D30 folded into cTouchAreaList::GetNumAreas on PC
    void SetOp(int op);  // 0x005028B0 folded into RacerNavMarker::SetServiceObject on PC
    void SetState(int state);  // 0x008B8730 folded into RacerAirShield::SetServiceObject on PC
    unsigned int GetSizeOfDataToProcess();  // 0x007B02A0 folded into NetMessage_RacerWeaponPodCollision::GetWeaponType on PC
    void SetSizeOfDataToProcess(unsigned int size);  // 0x00609E80 folded into NetMessage_RacerFinished::SetReason on PC
    void * GetDataPtr();  // 0x007FB5C0 folded into SumoNet::NetManager::GetMatchSearch on PC
    void SetDataPtr(void *data);  // 0x00609E50 folded into RacerAudio::SetServiceObject on PC
    unsigned int GetSizeOfData();  // 0x007FB300 folded into NetMessage_DestroyWeapon::GetRacer on PC
    void SetUserDataPtr(void *data);  // 0x00609E60 folded into AllStar::RacerAllStarPower::SetServiceObject on PC
    void * GetUserDataPtr();  // 0x00609E70 folded into StatTimer::GetHash on PC
    SlAsyncFileJob(SlFileHandle*, int);  // 0x00609DF0
    void SetJobCancelled();  // 0x00609E20
    void SetSizeOfData(unsigned int);  // 0x00609E40
    unsigned int GetJobChunkSize();  // 0x00609E90
    void CleanUp();  // 0x00609EB0
    void SetMaxProcessSize(unsigned int);  // 0x00707460
    int GetOp();  // 0x007D2EA0
    void SetFlags(unsigned int);  // 0x007EDA40 [callgraph2]

    unsigned int m_flags; // +0x0
    unsigned int m_cancelled; // +0x4
    unsigned int m_maxProcessSize; // +0x8
    unsigned int m_sizeOfData; // +0xC
    unsigned int m_sizeOfDataToProcess; // +0x10
    void * m_pData; // +0x14
    void * m_pUserData; // +0x18
    int m_op; // +0x1C
    int m_state; // +0x20
    SlFileHandle * m_pFileHandle; // +0x24
};

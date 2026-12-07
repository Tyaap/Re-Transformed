#pragma once
#include "SlCore/Common/SlStringT.h"
#include "RaceNetReplayTypes.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"

class RaceNetReplay;
class SlAsyncFileJob;

class ReplayFileEvent : public SlFileEventHandler
{
public:
    virtual void OnEvent(SlAsyncFileJob*) override; // 0x007028C0

    RaceNetReplay * m_pReplay; // +0x4
};

namespace SumoNet { class NetMessage; }

// Guessed: the names (behaviour). The file job of the replay (load / save) in m_fileState; ReplayFileEvent::OnEvent moves 1 and 3 on. The old kFileState_Saved = 3 was the saving state.
enum RaceNetReplayFileState
{
    RaceNetReplayFileState_None = 0,
    RaceNetReplayFileState_Loading = 1,  // the file read in flight; its close event calls OnLoaded
    RaceNetReplayFileState_Loaded = 2,  // OnLoaded found a good file
    RaceNetReplayFileState_Saving = 3,  // SaveReplay's writes in flight
    RaceNetReplayFileState_Saved = 4,  // the close event of the save
    RaceNetReplayFileState_Bad = 5,  // OnLoaded found no end marker / version 5
};

// Guessed: the names (behaviour). What the replay does, in m_mode: Stop, StartRecording and StartPlaying set it.
enum RaceNetReplayMode
{
    RaceNetReplayMode_Stopped = 0,
    RaceNetReplayMode_Recording = 1,
    RaceNetReplayMode_Playing = 2,
};

class RaceNetReplay
{
public:
    virtual ~RaceNetReplay(); // 0x00702C70

    void RecordNetMessage(const SumoNet::NetMessage *message);
    void LoadReplay(SlStringT<char> path);
    void Reset();
    void CreateReplay(SlStringT<char> path);
    static int ms_ReplayCamCurrentRacer;  // 0x00BD0DC8
    static int ms_ReplayCamTargetRacer;  // 0x00BD0DCC
    static float ms_ReplayFov;  // 0x00B728B4
    static float ms_ReplayTimeScale;  // 0x00B727F4

    // Reset();  // 0x00701AD0
    void ReadRacersData();  // 0x00701BB0
    void ReadStoredMessages();  // 0x00701CC0
    void InitialiseRecording();  // 0x00701DC0
    void StartRecording();  // 0x00701E40
    void StartPlaying();  // 0x00701E60
    void Stop();  // 0x00701E70
    void Pause(bool);  // 0x00701E80
    unsigned char IsPaused();  // 0x00701E90
    void Rewind();  // 0x00701EA0
    bool ValidRacersData();  // 0x00701FC0
    void SaveReplay();  // 0x00702020
    void OnLoaded();  // 0x00702240
    bool IsLoaded();  // 0x007023C0
    bool IsRecording();  // 0x007023D0
    // CreateReplay(SlStringT<char>);  // 0x007023E0
    void Render();  // 0x00702460
    void StoreRacersData();  // 0x00702520
    // RecordNetMessage(const SumoNet::NetMessage*);  // 0x00702670
    // LoadReplay(SlStringT<char>);  // 0x007027A0
    RaceNetReplay();  // 0x00702910
    // ~RaceNetReplay();  // 0x00702AD0
    void Update(unsigned int);  // 0x00702B70

    ReplayFileEvent m_fileEvents; // +0x4
    int m_mode; // +0xC
    unsigned int m_replayTimeMs; // +0x10
    float m_replayTime; // +0x14
    unsigned int m_storeTimer; // +0x18
    unsigned int m_frame; // +0x1C
    unsigned int m_nextMessage; // +0x20
    RaceNetReplayFileState m_fileState; // +0x24
    bool m_paused; // +0x28
    SlStringT<char> m_path; // +0x2C
    char * m_pLoadBuffer; // +0x4C
    unsigned int m_loadSize; // +0x50
    unsigned int m_numFrames; // +0x54
    RaceNetReplayFrame m_frames[3000]; // +0x58
    unsigned int m_numMessages; // +0x3AC738
    RaceNetReplayMessage m_messages[2048]; // +0x3AC73C
    unsigned int m_racerWords[10]; // +0x3D073C
    unsigned int m_aiMask; // +0x3D0764
    unsigned int m_numRacers; // +0x3D0768
    unsigned int m_characters[10]; // +0x3D076C
    unsigned int m_event; // +0x3D0794
    unsigned int m_track; // +0x3D0798
};

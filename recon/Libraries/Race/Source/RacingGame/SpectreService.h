#pragma once
#include "Libraries/Race/Source/RacingGame/ZeitgeistTypes.h"

class Racer;

class Zeitgeist
{
public:
    static int ZipBuffer(void*, unsigned int*, const void*, unsigned int);  // 0x004A1BC0
    void RecordDirect(const SlSimdMath::SlMatrix4&, int, float);  // 0x00899250
    void FinishRecord();  // 0x00899560
    bool UnzipBuffer(const void*, void*, unsigned int, unsigned int*);  // 0x008995E0
    bool Decompress(void*);  // 0x00899640
    void CopyFrom(const Zeitgeist&);  // 0x00899C00
    void Reset();  // 0x00899E30
    void Record(Racer*, float);  // 0x00899EF0
    int EndRecord();  // 0x00899F60
    bool LoadPersonalBest(unsigned int, bool);  // 0x00899FF0
    void Playback(float, SlSimdMath::SlMatrix4*, int*);  // 0x0089A060
    bool Compress(void*, unsigned int, unsigned int*);  // 0x0089A540 [callers2]
    void SaveBuffer(unsigned int, float, unsigned int, bool);  // 0x0089AAB0
    unsigned int ReadCompressedBuffer(void*);  // 0x0089AB40

    Racer * m_pRacer; // +0x0
    ZeitgeistSample m_samples[600]; // +0x10
    ZeitgeistModeChange m_modeChanges[8]; // +0x4B10
    float m_length; // +0x4B50
    int m_lastFrame; // +0x4B54
    float m_rate; // +0x4B58
    unsigned int m_characterHash; // +0x4B5C
    int m_lastDriveMode; // +0x4B60
    int m_numModeChanges; // +0x4B64
    float m_firstDistance; // +0x4B68
    float m_lastDistance; // +0x4B6C
};

#include "Libraries/Race/Source/RacingGame/Doppelganger.h"

class Spectre
{
public:
    void Reset(Racer* racer);  // no PC copy (inlined)
    void Start();  // no PC copy (inlined)
    void Stop();  // no PC copy (inlined)
    ~Spectre();  // 0x00899100
    Spectre();  // 0x0089A8F0
    void Update(float);  // 0x0089A9D0

    Zeitgeist m_recording; // +0x0
    Doppelganger m_model; // +0x4B70
    float m_playback; // +0x4C00
    int m_playing; // +0x4C04
};

#include "Libraries/Race/Source/ServiceBase.h"

class SpectreService : public ServiceBase
{
public:
    virtual ~SpectreService(); // 0x00899AC0
    virtual void InitialiseService(); // 0x0089AFC0
    virtual void SetServiceObject(void*); // 0x008991C0
    virtual void UpdateService(float); // 0x00899B00
    virtual void UpdateServicePostIntegrate(float); // 0x0089AEF0
    virtual void Render(); // 0x0075B850
    virtual void OnGameStop(); // 0x00899A80

    // ~SpectreService();  // 0x00899110
    float GetStaffTime(unsigned int);  // 0x00899210
    float GetLeaderboardTime(unsigned int);  // 0x00899230 [callgraph2]
    void ChangeDoppelgangerCharacter(unsigned int, unsigned int*);  // 0x008999E0
    void UpdateDoppelgangerCharacter();  // 0x00899A50
    void StopRecording();  // 0x00899BE0
    void StartPlayback();  // 0x00899D60
    void StartStaffPlayback(int);  // 0x00899D90
    void EndStaffPlayback(int);  // 0x00899DD0
    void StartLeaderboardSpectrePlayback(int);  // 0x00899DF0
    void StartRecord(float);  // 0x0089A910
    int EndRecord();  // 0x0089A940
    void SwapBuffers();  // 0x0089A950
    bool LoadPersonalBest(unsigned int, bool);  // 0x0089A960
    bool LoadStaff(void*, int);  // 0x0089A970
    bool LoadLeaderboard(void*, int);  // 0x0089A9A0
    void WriteDataToDisk(unsigned int, float);  // 0x0089ABB0
    SpectreService();  // 0x0089AD80 [file-fp]
    void Reset();  // 0x0089AE20
    void SavePersonalBest(unsigned int, float, unsigned int, bool);  // 0x0089AF80
    unsigned int GetRecordingData(void*);  // 0x0089AFB0

    Spectre m_ownSpectre; // +0x20
    Spectre m_staffSpectres[4]; // +0x4C30
    Spectre m_leaderboardSpectres[1]; // +0x17C70
    Zeitgeist m_recorder; // +0x1C880
    float m_recordClock; // +0x213F0
    int m_recording; // +0x213F4
    Racer * m_pRacer; // +0x213F8
};

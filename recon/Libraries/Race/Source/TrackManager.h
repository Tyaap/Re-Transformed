#pragma once
#include "SlCore/Common/SlStringT.h"

class Track;
class TrackInfo;
class World;

class TrackManager
{
public:
    int IsLoading();  // 0x0045FC10 folded into Race_GameTypeBase::OverridePositionsAsSecondary on PC; returns 0
    TrackManager(World*);  // 0x0075DE30
    void Update(float);  // 0x0075DE50
    void PostCarUpdate(float);  // 0x0075DE60
    ~TrackManager();  // 0x0075DE70
    Track * CreateTrack(TrackInfo*, SlStringT<char>&);  // 0x0075DED0 [callers2]

    Track * m_pTrack; // +0x0
    World * m_pWorld; // +0x4
};

class SlFileHandle;

class TrackCreation
{
public:
    // ~TrackCreation();  // 0x0075DEC0

    unsigned char m_flags[7]; // +0x0
    SlStringT<char> m_path; // +0x8
    SlFileHandle * m_pPvsFile; // +0x28
    unsigned int m_pNavFile; // +0x2C
    unsigned int m_pLightingFile; // +0x30
};

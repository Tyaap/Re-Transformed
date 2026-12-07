#pragma once

class cNetwork
{
public:
    // Guessed: the names (the state comment in cNetwork.cpp). The online state, in m_networkState; Failed has no
    // writer.
    enum
    {
        kNetworkState_Idle = 0,
        kNetworkState_Start = 1,
        kNetworkState_CreateGame = 2,
        kNetworkState_Creating = 3,
        kNetworkState_Searching = 4,
        kNetworkState_TryJoin = 5,
        kNetworkState_NotFound = 6,
        kNetworkState_MatchFull = 7,
        kNetworkState_Joining = 8,
        kNetworkState_Joined = 9,
        kNetworkState_Failed = 10,
        kNetworkState_Error = 0xD
    };

    cNetwork();
    void Clear();
    static unsigned int m_uSelectedTrack;
    ~cNetwork();
    bool GetIsPartyPlayMode();  // 0x0072EB40
    void Reset(bool);  // 0x0072EB80 [callgraph3]
    // cNetwork();  // 0x0072EBC0
    void Update();  // 0x0072EC00
    void SetNetworkState(int);  // 0x007E9780

    bool m_unknown0; // +0x0
    int m_networkState; // +0x4
    int m_joinAttempt; // +0x8
    int m_gameMode; // +0xC
    unsigned int m_playerMax; // +0x10
    unsigned int m_privateMax; // +0x14
    unsigned int m_comMax; // +0x18
    unsigned int m_joinStep; // +0x1C
    unsigned int m_unknown20; // +0x20
    unsigned int m_unknown24; // +0x24
    unsigned int m_unknown28; // +0x28
    unsigned int m_unknown2C; // +0x2C
    unsigned int m_unknown30; // +0x30
    unsigned int m_unknown34; // +0x34
    unsigned int m_unknown38; // +0x38
    unsigned int m_unknown3C; // +0x3C
    unsigned int m_unknown40; // +0x40
    unsigned int m_unknown44; // +0x44
    char m_unknown48[0x4];
    unsigned int m_unknown4C; // +0x4C
    unsigned int m_subMode; // +0x50
    bool m_invited; // +0x54
    bool m_searchShown; // +0x55
};

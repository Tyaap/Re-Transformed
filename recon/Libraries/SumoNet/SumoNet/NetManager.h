#pragma once
#include "NetBandwidthStats.h"

class NetBoardsRankings;
struct NetBoardsRankingsData;
namespace SumoNet { class NetEvents; }
namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetMatchInviteJoin; }
namespace SumoNet { class NetMatchSearch; }
namespace SumoNet { class NetMatchesBlocked; }
namespace SumoNet { class NetParty; }
namespace SumoNet { class NetPlay; }
namespace SumoNet { class NetQuickMatch; }
namespace SumoNet { class NetTestBed; }
namespace SumoNet { class NetVoiceManager; }

namespace SumoNet {
class NetManager
{
public:
    // m_flags. Guessed: the names.
    enum
    {
        kFlag_Online = 0x1,
        kFlag_PreUpdated = 0x2
    };

    SumoNet::NetMatch *GetMatch();  // 0x00707470
    SumoNet::NetMatchSearch *GetMatchSearch();  // 0x007FB5C0
    void CreateMatchSearch();  // 0x0047E950
    void Release();
    SumoNet::NetVoiceManager *GetVoiceManager();  // 0x00609E30 folded into SumoNet::NetMatch::GetErrorCode on PC
    SumoNet::NetMatchesBlocked *GetMatchesBlocked();  // 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC
    SumoNet::NetEvents *GetEvents();  // 0x008FF170 folded into CriMvEasyFileReaderMem::GetOpenStatus on PC
    ~NetManager() { Release(); }
    NetManager();  // 0x0047E480
    void Initialise(int);  // 0x0047E4E0
    void ClearSession();  // 0x0047E670
    void SoftReset(bool);  // 0x0047E6B0
    void Update();  // 0x0047E7D0
    NetBoardsRankingsData* GetRankingsData();  // 0x0047E930
    void RegisterPlay(SumoNet::NetPlay*);  // 0x0047E940
    // CreateMatchSearch();  // 0x0047E950
    void DestoryQuickMatch();  // 0x0047E9C0
    void CreateMatchInviteJoin();  // 0x0047EA50
    void DestoryMatchInviteJoin();  // 0x0047EAF0
    // Release();  // 0x0047EB70
    // GetMatchSearch();  // 0x007FB5C0

    unsigned int m_flags; // +0x0
    SumoNet::NetVoiceManager * m_pVoice; // +0x4
    SumoNet::NetMatch * m_pMatch; // +0x8
    SumoNet::NetParty * m_pParty; // +0xC
    SumoNet::NetPlay * m_pPlay; // +0x10
    SumoNet::NetMatchSearch * m_pMatchSearch; // +0x14
    SumoNet::NetQuickMatch * m_pQuickMatch; // +0x18
    SumoNet::NetMatchInviteJoin * m_pMatchInviteJoin; // +0x1C
    SumoNet::NetMatchesBlocked * m_pMatchesBlocked; // +0x20
    NetBoardsRankings * m_pRankings; // +0x24
    SumoNet::NetEvents * m_pEvents; // +0x28
    SumoNet::NetBandwidthStats * m_pBandwidthStats; // +0x2C
    SumoNet::NetTestBed * m_pTestBed; // +0x30
    int m_unknown34; // +0x34
    unsigned int m_unknown38; // +0x38
    unsigned int m_gameId; // +0x3C
    bool m_platformOnline; // +0x40
};

extern NetManager g_NetManager;
}

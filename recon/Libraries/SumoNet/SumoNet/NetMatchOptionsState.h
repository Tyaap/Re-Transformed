#pragma once
#include "SumoNetMatchOptions.h"
#include "HostState.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetMatchOptionsState : public SumoNet::HostState
{
public:
    // NetMatch's state slot and the property numbers (m_options' members, the lobby name). Guessed: the names.
    enum
    {
        kSlot = 2,
        kProperty_Ranked = 0,
        kProperty_Party = 1,
        kProperty_PlayerMax = 2,
        kProperty_PrivateMax = 3,
        kProperty_ComMax = 4,
        kProperty_LevelId = 5,
        kProperty_LevelOptions = 6,
        kProperty_MatchMode = 7,
        kProperty_SubMatchMode = 8,
        kProperty_RoundState = 9,
        kProperty_CountDown = 10,
        kProperty_Difficulty = 11,
        kProperty_RoundNum = 12,
        kProperty_NumRounds = 13,
        kProperty_RoundProgress = 14,
        kProperty_RandomSeed = 15,
        kProperty_LobbyName = 16
    };

    // Guessed: the names (the old file-local consts of RaceNetworkManager.cpp). The round of the match, in m_options.m_roundState (Get / SetRoundState); Voting the track vote count down.
    enum RoundState { RoundState_Idle = 0, RoundState_Starting = 1, RoundState_Voting = 2, RoundState_Started = 3 };
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00470430
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00470730
    virtual void WriteProperty(unsigned int, SumoNet::NetOutPacket&) const override; // 0x00470A10
    virtual void ReadProperty(SumoNet::NetInPacket&) override; // 0x00470C70
    virtual int CalculateChecksum() const override; // 0x004713A0

    NetMatchOptionsState &operator=(const SumoNet::NetMatchOptionsState&);  // 0x00471FA0
    void Reset() { m_options.m_roundState = RoundState_Idle; m_options.m_levelOptions = 0; m_options.m_countDown = 0; m_options.m_matchMode = 0; m_options.m_subMatchMode = 0; m_options.m_difficulty = 0; m_options.m_numRounds = 0; m_options.m_roundNum = 0; m_options.m_roundProgress = 0; m_options.m_ranked = 0; m_options.m_party = 1; m_options.m_playerMax = 4; m_options.m_privateMax = 0; m_options.m_comMax = 0; m_options.m_levelId = 0; m_lobbyName[0] = '?'; m_lobbyName[1] = '\0'; m_options.m_randomSeed = 0; }

    NetMatchOptionsState();  // 0x00470450
    NetMatchOptionsState(bool, bool, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, const char*);  // 0x00470490
    void Write(SumoNet::NetOutPacket&, bool) const;  // 0x00470590
    void SetParty(bool);  // 0x00470EE0
    void SetMatchMode(unsigned int);  // 0x00470F40
    void SetSubMatchMode(unsigned int);  // 0x00470F90
    void SetRoundState(int);  // 0x00470FF0
    void SetLevelId(int);  // 0x00471050
    void SetLevelOptions(int, int, int);  // 0x004710B0
    void SetCountDown(int);  // 0x00471120 [callgraph3]
    void SetDifficulty(int);  // 0x00471190
    void SetRoundProgress(int);  // 0x004711F0
    void SetRandomSeed(unsigned short);  // 0x00471250
    unsigned int IsParty() const;  // 0x004712A0
    unsigned int GetMatchMode() const;  // 0x004712B0
    unsigned int GetSubMatchMode() const;  // 0x004712C0
    unsigned int GetPlayerMax() const;  // 0x004712D0
    unsigned int GetPrivateMax() const;  // 0x004712E0
    unsigned int GetComMax() const;  // 0x004712F0
    int GetRoundState() const;  // 0x00471300 [callgraph3]
    unsigned int GetLevelId() const;  // 0x00471310
    unsigned int GetLevelOption(int) const;  // 0x00471320
    unsigned int GetCountDown() const;  // 0x00471340 [callgraph2]
    unsigned int GetDifficulty() const;  // 0x00471350
    int GetNumRounds() const;  // 0x00471360
    unsigned int GetRoundNum() const;  // 0x00471370
    int GetRoundProgress() const;  // 0x00471380
    unsigned short GetRandomSeed() const;  // 0x00471390
    // operator=(const SumoNet::NetMatchOptionsState&);  // 0x00471FA0

    SumoNet::NetMatchOptions m_options; // +0x8
    char m_lobbyName[56]; // +0x18
};
}

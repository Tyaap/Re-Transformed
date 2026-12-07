#pragma once
struct FeLicenceInfo;

namespace SumoNet { class NetMatchOptionsState; }

// The game type of a net match (NetMatchOptionsState::Get / SetMatchMode, Network_GetGameType, cNetwork::m_gameMode).
// 0 .. 0xB: after the event names RaceApp_FrontEndManager::GetNetworkTypeName gives them (2, 3, 5 and 0xC unnamed).
// Guessed: the names from 0xD, after the matchmaking lists (race, battle, lucky dip) and party play.
enum NetGameType
{
	NetGameType_NetworkRace = 0,
	NetGameType_CaptureTheChao = 1,
	NetGameType_BattleArena = 4,
	NetGameType_Swag = 6,
	NetGameType_CrazyConga = 7,
	NetGameType_TargetSmash = 8,
	NetGameType_GateChallenge = 9,
	NetGameType_Pursuit = 0xA,
	NetGameType_Barriers = 0xB,
	NetGameType_Race = 0xD,
	NetGameType_Battle = 0xE,
	NetGameType_LuckyDip = 0xF,
	NetGameType_PartyPlay = 0x10,
	NetGameType_None = 0x11,
};

// NetworkFEHelpers.cpp: its free functions
void Network_Reset(bool full);                                                                                                                         // 0x006FF550
void Network_Init();                                                                                                                                   // 0x006FF570
bool Network_IsJoinedGame();                                                                                                                           // 0x006FF5C0
bool Network_IsNetworkGame();                                                                                                                          // 0x006FF5E0
bool Network_IsError();                                                                                                                                // 0x006FF600
bool Network_AreErrorsHandled();                                                                                                                       // 0x006FF620
bool Network_IsMatchFullError();                                                                                                                       // 0x006FF640
void Network_SetPlaylistIndex(unsigned int index);                                                                                                     // 0x006FF680
unsigned int Network_GetPlaylistIndex();                                                                                                               // 0x006FF6C0
void Network_SetGameTrack(unsigned int track);                                                                                                         // 0x006FF700
unsigned int Network_GetGameTrack();                                                                                                                   // 0x006FF740
void Network_SetGameVoteOptions(unsigned int option0, unsigned int option1, unsigned int option2);                                                     // 0x006FF780
unsigned int Network_GetGameVoteOption(unsigned int index);                                                                                            // 0x006FF7C0
unsigned int Network_GetGameType();                                                                                                                    // 0x006FF800
unsigned int Network_GetMatchmakingGameIndex();                                                                                                        // 0x006FF840
void Network_SetDifficulty(unsigned int difficulty);                                                                                                   // 0x006FF8A0
unsigned int Network_GetDifficulty();                                                                                                                  // 0x006FF8E0
void Network_StartGameSearch(bool lan, unsigned char mask, const SumoNet::NetMatchOptionsState& options, bool invited);                          // 0x006FF9C0
bool Network_IsNotSearching();                                                                                                                         // 0x006FFAF0
void Network_SortMatchesFound();                                                                                                                       // 0x006FFB10
int Network_GetFoundNum();                                                                                                                             // 0x006FFB40
bool Network_IsMatchIdle();                                                                                                                            // 0x006FFB60
unsigned int Network_GetNumPlayingPeers();                                                                                                             // 0x006FFB90
int Network_GetNumPlayers();                                                                                                                           // 0x006FFC10
int Network_GetNumHumanPlayers();                                                                                                                      // 0x006FFC50
const char* Network_GetPlayerName(unsigned int index);                                                                                                 // 0x006FFC90
bool Network_IsRacerRanked(int index);                                                                                                                 // 0x006FFDE0
bool Network_AmIHost();                                                                                                                                // 0x006FFE40
void Network_ClientMatchNotify();                                                                                                                      // 0x006FFE70
void Network_StartVoteCountDown(unsigned int seconds);                                                                                                 // 0x006FFEB0
bool Network_HasCountdownStarted();                                                                                                                    // 0x006FFF10
void Network_StopCountdown();                                                                                                                          // 0x006FFF50
int Network_GetCountDown();                                                                                                                            // 0x006FFFA0
bool Network_IsGameStarted();                                                                                                                          // 0x006FFFD0
void Network_RefreshManagerSession();                                                                                                                  // 0x00700010
bool Network_IsGameRunning();                                                                                                                          // 0x00700040
bool Network_AmIInGame();                                                                                                                              // 0x00700070
void Network_EndGame();                                                                                                                                // 0x007000B0
bool Network_IsReturningToLobby();                                                                                                                     // 0x007000E0
void Network_ReturnToLobby();                                                                                                                          // 0x00700130
bool Network_IsMyGameEnded();                                                                                                                          // 0x00700180
void Network_SetMyGameEnded();                                                                                                                         // 0x007001D0
bool Network_HaveAllGamesEnded();                                                                                                                      // 0x00700220
int Network_GetLocalPadIndex(unsigned int index);                                                                                                      // 0x007002A0
void Network_RequestLocalCharacter(unsigned int pad, unsigned int character);                                                                          // 0x00700340
bool Network_IsLocalCharacterConfirmed(unsigned int pad);                                                                                              // 0x007003A0
void Network_ClearLocalCharacter(unsigned int pad);                                                                                                    // 0x00700460
unsigned int Network_GetLocalCharacterNetworkId(unsigned int pad);                                                                                     // 0x007004A0
unsigned int Network_GetCharacter(unsigned int index);                                                                                                 // 0x007004E0
bool Network_IsCharacterAvailable(unsigned int character);                                                                                             // 0x00700520
bool Network_IsPlayerAI(unsigned int index);                                                                                                           // 0x00700600
bool Network_IsMatchInvite();                                                                                                                          // 0x00700640
void Network_ClearResetEvent();                                                                                                                        // 0x007006F0
bool Network_IsVoting();                                                                                                                               // 0x00700710
void Network_ResetVotes();                                                                                                                             // 0x00700750
void Network_SetLocalVoteOption(unsigned int pad, unsigned int option);                                                                                // 0x007007E0
unsigned int Network_GetWinningVote();                                                                                                                 // 0x00700830
unsigned int Network_GetVote(unsigned int option);                                                                                                     // 0x00700940
void Network_IncrementLocalScore(unsigned int pad, unsigned int score);                                                                                // 0x00700A70
void Network_SetLocalRankStats(unsigned int pad, unsigned int stat0, unsigned int stat1, unsigned int stat2, unsigned int stat3, unsigned int stat4);  // 0x00700AC0
void Network_SetLocalStickers(unsigned int pad, unsigned int first, unsigned int second, unsigned int third);                                          // 0x00700B20
void Network_FindNewHost();                                                                                                                            // 0x00700B80
void Network_ShowFriendsUI();                                                                                                                          // 0x00700BC0
void Network_ShowInviteUI(unsigned int);                                                                                                               // 0x00700BE0
bool Network_IsLicenceReceived();                                                                                                                      // 0x00700C00
bool Network_IsLicenceError();                                                                                                                         // 0x00700C20
FeLicenceInfo* Network_GetReceivedLicence();                                                                                                                    // 0x00700C40
int Network_GetPadMask(bool firstPadOnly);                                                                                                             // 0x00700C70
bool Network_IsLobbyReady();                                                                                                                           // 0x00700C90
int Network_GetRaceProgress();                                                                                                                         // 0x00700CF0
int Network_LobbyGetLocalPadIndex(unsigned int index);                                                                                                 // 0x00700E30
int Network_LobbyGetNumPlayers();                                                                                                                      // 0x00700EB0
int Network_LobbyGetCharacter(unsigned int index);                                                                                                     // 0x00700F30
const char* Network_LobbyGetName(unsigned int index);                                                                                                  // 0x00700FC0
bool Network_LobbyIsLocal(unsigned int index);                                                                                                         // 0x00701000
void Network_LobbyTransferHost(unsigned int index);                                                                                                    // 0x00701060
bool Network_LobbyIsInGame(unsigned int index);                                                                                                        // 0x00701090
void Network_LobbyRequestLicence(unsigned int index);                                                                                                  // 0x007010C0
int Network_LobbyGetScore(unsigned int index);                                                                                                         // 0x00701110
void Network_LobbyGetStickers(unsigned int index, int& first, int& second, int& third);                                                                // 0x00701150
unsigned int Network_LobbyGetRating(unsigned int index);                                                                                               // 0x007011A0
unsigned char Network_GetGridPos(unsigned int index);                                                                                                  // 0x00701210
int Network_LobbyIsMuted(unsigned int index);                                                                                                          // 0x00701250
void Network_LobbyToggleMute(unsigned int index);                                                                                                      // 0x007012B0
void Network_InitGame();                                                                                                                               // 0x00701340
bool Network_IsPlayerLocal(unsigned int index);                                                                                                        // 0x00701470
void Network_StartGameCountDown(unsigned int seconds);                                                                                                 // 0x00701490
void Network_InstallMatchCallbacks();                                                                                                                  // 0x00701590
void Network_JoinSearchResultGame(bool lan, unsigned int index, unsigned char mask, bool invited);                                                 // 0x007018E0
void Network_SetUnlockedCharacters();                                                                                                                  // 0x007019D0
unsigned char Network_GetAllInvitePads();
int Network_GetInviteAcceptedPad();
void Network_CreateGame(bool lan, unsigned char mask, unsigned int levelId, unsigned int gameType, unsigned int subMode, unsigned int playerMax, unsigned int privateMax, unsigned int comMax, unsigned int numRounds, unsigned int difficulty);
void Network_GetOptions(unsigned int& playerMax, unsigned int& privateMax, unsigned int& track, unsigned int& gameType, unsigned int& comMax, unsigned int& numRounds, unsigned int& round, unsigned int& difficulty);

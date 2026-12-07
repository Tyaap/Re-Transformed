#pragma once

class TimeTrialPlayer;

class CSizedStringGen;
class Racer;

// UIDataFunctions.cpp: its free functions
int GetPlacingScreenPointsForRacer(int racerIndex);                              // 0x0085C570
bool GetHasPlayerEarnedMod(int racerIndex);                                      // 0x0085C5A0
char* GetPlayerModEarnedTitleText(int player);                                   // 0x0085C5F0
char* GetPlayerModEarnedDescriptionText(int player);                             // 0x0085C610
unsigned int GetLevelForXP(int xp);                                              // 0x0085C630
int GetXPForLevel(unsigned int level);                                           // 0x0085C670
int GetPlayerEarnedXPTrophyPoints(int player);                                   // 0x0085C690
int GetPlayerEarnedXPOutcomePoints(int player);                                  // 0x0085C6B0
unsigned int GetModNameForLevel(int level, unsigned int racerId);                // 0x0085C6F0
unsigned int GetModHashForLevel(int level, unsigned int racerId);                // 0x0085C780
bool GetHasEarnedLicenseUpgrade();                                               // 0x0085C810
const char* GetLicenseUpgradeText();                                             // 0x0085C8A0
const char* GetLicenseUpgradeIcon();                                             // 0x0085C950
int GetNumberOfStickersEarned();                                                 // 0x0085CA00
char* GetStickerEarnedIcon(unsigned char slot);                                  // 0x0085CA10
unsigned int GetStickerEarnedTitleHash(int sticker);                             // 0x0085CA50
unsigned int GetStickerEarnedTextHash(int sticker);                              // 0x0085CA80
bool GetHasEarnedTracks();                                                       // 0x0085CAB0
int GetNumberOfTracksEarned();                                                   // 0x0085CAC0
bool GetHasEarnedGameMode();                                                     // 0x0085CAD0
const char* GetGrandPrixSecondaryGoalOutcomeIcon(int racerIndex, int round);     // 0x0085CAE0
unsigned int GetSelectedWTChapter();                                             // 0x0085CB30
unsigned int GetSelectedWTEvent();                                               // 0x0085CBC0
int GetWorldTourEventNumberOfStarsToEnable();                                    // 0x0085CC40
bool GetWorldTourEventShowMultiplayerLeaderboardPanel();                         // 0x0085CC60
unsigned int GetWorldTourEventNumberMuliplayerDetailsToShow();                   // 0x0085CC80
int GetNumberOfAwardsToDisplay();                                                // 0x0085CC90
unsigned int GetAwardsAwardTitle(unsigned char award);                           // 0x0085CCA0
unsigned int GetAwardsAwardDescription(unsigned char award);                     // 0x0085CCE0
const char* GetAwardsAwardGamerScore(unsigned char award);                       // 0x0085CD20
const char* GetAwardsAwardNumber(unsigned char award);                           // 0x0085CD70
const char* GetAwardsAwardSticker(int award);                                    // 0x0085CDD0
unsigned char GetTimeTrialBeatenStaffGhosts();                                   // 0x0085CF50
float GetOldBestCurrentTimeTrialTime();                                          // 0x0085CF80
int GetPlayerTimeTrialPosition(unsigned int board);                              // 0x0085CFB0
bool GetIsPlayerTimeTrialPosition(int position, unsigned int board);             // 0x0085D080
unsigned int GetPartyPlayScoreHeading();                                         // 0x0085D120
void GetPartyPlayScoreValue(int racerIndex, CSizedStringGen* out);             // 0x0085D1B0
int GetXPNeededForFullLevel(unsigned int level);                                 // 0x0085D440
int GetPlayerEarnedXPDrivingPoints(int index);                                   // 0x0085D4A0
int GetPlayerEarnedXPWeaponPoints(int index);                                    // 0x0085D4E0
bool GetHasEarnedStickers();                                                     // 0x0085D520
const char* GetPlayerGametagString(int racerId);                                 // 0x0085D530
const char* GetAwardsPlayerNameString(unsigned char award);                      // 0x0085D5C0
const char* GetProfileStickerForRacer(int racerIndex, unsigned int slot);        // 0x0085D610
const char* GetAwardsAwardPlayerSticker(unsigned int award, unsigned int slot);  // 0x0085D730
const char* GetTopThreePlayerSticker(unsigned int position, unsigned int slot);  // 0x0085D790
const char* GetTopThreePlayerNameString(int position);                           // 0x0085D7D0
float GetBestCurrentTimeTrialTime();                                             // 0x0085D9B0
const char* GetPlayerModEarnedIcon(int);                                         // 0x0085DB00
int GetPlayerEarnedXP(int index);                                                // 0x0085DB70
int GetPlayerCurrentXP(int index);                                               // 0x0085DC80
void GetWorldTourEventOutcomeString(char* out, int racer);                       // 0x0085DD80
int GetRacerPoints(Racer* racer);                                              // 0x0085E5D0
int GetRacerDelta(Racer* racer);                                               // 0x0085E640
int GetRacerPointsTotal(Racer* racer);                                         // 0x0085E740

unsigned int GetControllerOptionsLayout(unsigned int);  // 0x0085C560
int GetRacerOnlinePoints(Racer* racer);               // 0x0085CE20
bool GetRacerFinished(Racer* racer);                  // 0x0085CE50
unsigned int GetNextRaceGPTrackInfoLine2(int round);    // 0x0085CE90
unsigned int GetNextRaceGPTrackImageHash(int round);    // 0x0085CEA0
unsigned int GetPlayerCurrentLevel(int character);      // 0x0085E7C0
unsigned int GetTrackEarnedText(int track);             // 0x0085ECF0
unsigned int GetTrackEarnedIcon(int track);             // 0x0085EE50
const char* GetGameModeEarnedText();                    // 0x0085EF50
unsigned int GetGameModeEarnedIcon();                   // 0x0085F050

TimeTrialPlayer GetTimeTrialPlayer(unsigned int row, unsigned int board);  // 0x0085E810

class RaceFinishOrder
{
public:
    ~RaceFinishOrder() {}
    static RaceFinishOrder *GetInstance() { static RaceFinishOrder s_instance; return &s_instance; }  // 0x0082BC00, a header inline (one static, guard 0x00C504D0)
    bool CanGetDelta() const { return m_pPreviousPlaces != 0 && m_pPlaces != 0; }
    int GetRacerDelta(unsigned int index) const { if (index < 10 && CanGetDelta()) { const unsigned int current = m_pPlaces[index]; const unsigned int previous = m_pPreviousPlaces[index]; if (current < previous) { return 1; } if (previous < current) { return -1; } } return 0; }
    int GetUserTotalScore(unsigned int index) const { if (index >= 10) { return 0; } return m_points[index]; }
    // GetInstance() static;  // 0x0082BC00
    void SetPoints(int, int);  // 0x0085CEB0
    RaceFinishOrder();  // 0x0085CEC0
    void SetPlace(int, int);  // 0x0085CF30

    int m_points[10]; // +0x0
    unsigned int m_places[10]; // +0x28
    unsigned int m_placesB[10]; // +0x50
    unsigned int * m_pPlaces; // +0x78
    unsigned int * m_pPreviousPlaces; // +0x7C
};

#pragma once
#include "SeCore/Common/SePtr.h"
#include "vector"
#include "cFrontEndScene.h"

class CSizedStringGen;
class RacerInfo;
class RacerModsInfo;
class SeWindowNode;
class cCharacterLoader;

class cCharacterSelectMulti : public ::cFrontEndScene
{
public:
    virtual ~cCharacterSelectMulti(); // 0x00848B50
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00850D50
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x0084B730
    virtual void PreUpdate() override; // 0x0084F9E0
    virtual void Update() override; // 0x00851390
    virtual void PostUpdate() override; // 0x00850E90
    virtual void ClearData() override; // 0x00846B30
    virtual void Finish() override; // 0x00847AD0

    static unsigned int m_uiSelectedChar[4];  // 0x00C51BA4
    static unsigned int m_uiSelectedMod[4];  // 0x00C51B90
    static ::std::vector<RacerInfo * > m_unlockedchars;  // 0x00C51C08

    void IsOnRandom(unsigned int);  // 0x00708BF0
    unsigned int GetNumSelectingPlayers();  // 0x008461B0 [fp-callees]
    int IsDRCPlayerInParty() { return 0; }  // the DRC player of the party; the PC has no DRC
    int GetNumScreens();  // 0x008461D0 [callgraph2]
    int HasSwitchFinished();  // 0x00846200
    void FillOutOldPlayerArray();  // 0x00846230
    unsigned int FindNewPlayerPadIndex();  // 0x00846270 [file-fp]
    void PlayModAudio(unsigned int, RacerInfo*);  // 0x008462D0 [const]
    bool IsMainGroupAnimFinished();  // 0x00846530
    bool IsOnRandomSlot(unsigned int);  // 0x008465C0
    static int GetRandomSlotWidth();  // 0x008465E0
    bool DoesPlayerNeedToPick(unsigned int);  // 0x00846600
    void GetPlayerScreenInfo(unsigned int, char**, unsigned int&, bool&, unsigned int&);  // 0x00846640 [callgraph2]
    bool IsCharacterMii(unsigned int);  // 0x00846740
    bool IsCharacterAvailable(unsigned int);  // 0x00846770
    void SortOutSelctability();  // 0x00846950
    void ShowCharacter(int);  // 0x00846A80
    void FlashMods(RacerInfo*, RacerModsInfo*, RacerModsInfo*, unsigned int);  // 0x00846C00
    void FixUpPips(unsigned int);  // 0x00847330
    static int FindVirtualGamepadPad();  // 0x00847A40
    void SelectMod(unsigned int, unsigned int);  // 0x00848040
    void TriggerFlash(unsigned int);  // 0x00848400
    // ~cCharacterSelectMulti();  // 0x00848920
    void CharactersLayoutChange();  // 0x00848A70 [scored]
    void SetUpGrid();  // 0x00848B90
    void UpdateStats(unsigned int, bool, bool, bool);  // 0x00849D80
    static int GetSelectedRacerHash(unsigned int);  // 0x0084B110
    void ConfirmMod(unsigned int);  // 0x0084B190
    void SortOutHighlighters(bool);  // 0x0084B7C0
    void SetHighlighters(unsigned int, unsigned int, bool, bool);  // 0x0084E0C0
    void SwitchToSinglePlayer();  // 0x0084E920
    void SwitchToMultiPlayer();  // 0x0084EE30 [callers2]
    cCharacterSelectMulti();  // 0x0084F460 [callgraph3]
    void ConfirmCharacter(unsigned int);  // 0x00850320

    char m_confirmed[5]; // +0x1C
    char m_choosingMod[5]; // +0x21
    char m_modConfirmed[5]; // +0x26
    char m_sceneName; // +0x2B
    char m_unknown2C[0x34];
    ::cCharacterLoader * m_pLoaders[5]; // +0x60
    char m_posNames[5][100]; // +0x74
    char m_hiliteNames[5][100]; // +0x268
    int m_settleFrames; // +0x45C
    char m_backingOut; // +0x460
    char m_noModShown; // +0x461
    unsigned int m_shownPlayers; // +0x464
    char m_touchBlocked; // +0x468
    char m_padBusy[5]; // +0x469
    char m_switchedRight[5]; // +0x46E
    CSizedStringGen * m_pTitleTexts[5]; // +0x474
    CSizedStringGen * m_pLevelTexts[5]; // +0x488
    char m_useSecondaryPad; // +0x49C
    unsigned int m_oldPads[4]; // +0x4A0
    char m_unknown4B0[0x4];
    SePtr<SeWindowNode > m_characterNode; // +0x4B4
    int m_unknown4BC; // +0x4BC
    char m_unknown4C0[0x4]; // up to the class size 0x4C4
};

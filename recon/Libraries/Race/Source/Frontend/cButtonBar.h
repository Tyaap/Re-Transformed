#pragma once

class CSizedStringGen;
class SlGamepad;
class cTouchAreaList;

class cButtonBar
{
public:
    ~cButtonBar();  // 0x0073E450
    void ShowFriendsListPrompt(bool);  // 0x0073E4D0 [scored]
    void SetFriendsPromptFlash(bool);  // 0x0073E570
    void UpdateFriendsListFlash();  // 0x0073E580
    void SetHelpText(unsigned int, unsigned int);  // 0x0073E610 [callgraph3]
    bool HasFinished();  // 0x0073E6E0 [callgraph3]
    void Kill();  // 0x0073E760 [callgraph3]
    int GetReplacedButtonPosition(int, int);  // 0x0073E7A0
    unsigned int GetReplacedButton(int, int);  // 0x0073E7C0
    cButtonBar();  // 0x0073E7E0
    void SetupTouchAreas(::cTouchAreaList*, int);  // 0x0073EC10
    void ReplaceText(unsigned char*, const unsigned char*, int, SlGamepad*, unsigned int, bool);  // 0x0073EEF0 [callgraph3]
    void RemapTextObjButtons(unsigned int, char*, SlGamepad*, unsigned int, bool);  // 0x0073F0D0 [callgraph3]
    void RemapTexureObjButton(unsigned int, char, SlGamepad*, unsigned int, bool);  // 0x0073F380 [fp-callees]
    void RefreshButtonPrompts(unsigned int, unsigned int);  // 0x0073F4D0
    void UpdatePartyMemberGfx(bool);  // 0x0073F780 [callgraph2]
    void TriggerOnOld();  // 0x00740090 [callgraph2]
    void TriggerOff();  // 0x007404F0 [callgraph3]
    void SetText(unsigned int, unsigned int, bool, int, bool, ...);  // 0x00740590
    void TriggerOn(bool, bool, bool, unsigned int, unsigned int, ::cTouchAreaList*);  // 0x00740950

    bool m_remember; // +0x0
    unsigned int m_helpText; // +0x4
    unsigned int m_savedHelp; // +0x8
    unsigned int m_helpScene; // +0xC
    unsigned int m_savedHelpScene; // +0x10
    CSizedStringGen * m_pGen1; // +0x14
    CSizedStringGen * m_pGen2; // +0x18
    CSizedStringGen * m_pGen3; // +0x1C
    CSizedStringGen * m_pSavedGen1; // +0x20
    CSizedStringGen * m_pSavedGen2; // +0x24
    CSizedStringGen * m_pSavedGen3; // +0x28
    CSizedStringGen * m_pGen7; // +0x2C
    char m_text1[256]; // +0x30
    char m_text2[256]; // +0x130
    char m_text3[256]; // +0x230
    char m_saved1[256]; // +0x330
    char m_saved2[256]; // +0x430
    char m_saved3[256]; // +0x530
    unsigned int m_memberIconOff[5]; // +0x630
    unsigned char m_party; // +0x644
    unsigned char m_savedParty; // +0x645
    unsigned int m_barMask; // +0x648
    SlGamepad * m_pGamepad; // +0x64C
    unsigned int m_gamepadIndex; // +0x650
    unsigned char m_partyPromptLoop; // +0x654
    char m_friendsHidden; // +0x655
    bool m_friendsFlash; // +0x656
    char m_extraPrompt; // +0x657
    unsigned int m_extraButton; // +0x658
};

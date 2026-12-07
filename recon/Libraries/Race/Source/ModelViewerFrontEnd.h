#pragma once
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameDatabaseRecords.h"
#include "SeCore/Common/SeManagerBase.h"
#include <vector>

class SE_RTTI;
class SeAttribute;
class SeMenu;

class ModelViewer_FrontEndManager : public SeManagerBase
{
public:
    virtual ~ModelViewer_FrontEndManager(); // 0x0068B3C0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00689AE0
    virtual int OnCreate() override; // 0x0068A050
    virtual void OnDelete() { SeManagerBase::OnDelete(); } // 0x0050CA90
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00689AB0
    virtual void OnRender() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x0068A3A0
    virtual void OnTrigger() override; // 0x0068A300
    virtual void OnStopTrigger() override; // 0x00683080
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0068B2C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0068B2C0
    virtual SeManagerBase * GetManager() const override; // 0x0068B2D0
    virtual int GetManagerListVisible() override; // 0x0068B2F0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0068B300
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0068B310
    virtual int OnOpen() override; // 0x005768C0
    virtual void OnPostManagersInitialised() override; // 0x00689AD0
    virtual void OnClose() override; // 0x0075B850
    virtual void OnInitialiseCompleted(); // 0x0068B580

    static int FindInList(const ::std::vector<SlStringT<char>> &list, const char *name);  // 0x00689BE0
    void PopulateCarList();
    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A41C
    static SE_RTTI m_SE_RTTI;  // 0x00EA7A38

    void SetupTooltips();  // 0x00689AF0 [fp-callees]
    // FindInList(const std::vector<SlStringT<char>,std::allocator<SlStringT<char>>>&, const char*) static;  // 0x00689BE0
    void UpdateMenu_CharacterSubItemList();  // 0x00689C60 [fp-callees]
    void UpdateMenu_EnvironmentSubItemList();  // 0x00689DB0 [fp-callees]
    void PopulateTrackList();  // 0x00689EF0
    void PopulateCharacterList();  // 0x00689FA0
    int MoveSelection(int*, int, int, char, char);  // 0x0068A090
    ModelViewer_FrontEndManager();  // 0x0068B210
    // ~ModelViewer_FrontEndManager();  // 0x0068B320
    // PopulateCarList();  // 0x0068B400

    unsigned int m_state; // +0xD0
    int m_currentMenu; // +0xD4
    unsigned int m_unknownD8; // +0xD8
    unsigned int m_unknownDC; // +0xDC
    int m_selectedCar; // +0xE0
    int m_selections[9]; // +0xE4
    unsigned int m_unknown108; // +0x108
    char m_unknown10C[0x4];
    int m_editingMenu; // +0x110
    ::std::vector<SlStringT<char>> m_carList; // +0x114
    ::std::vector<SlStringT<char>> m_trackList; // +0x124
    ::std::vector<SlStringT<char>> m_characterList; // +0x134
    ::std::vector<SlStringT<char>> m_list144; // +0x144
    DatabaseGroup * m_pTrackGroup; // +0x154
    DatabaseGroup * m_pRacerGroup; // +0x158
};

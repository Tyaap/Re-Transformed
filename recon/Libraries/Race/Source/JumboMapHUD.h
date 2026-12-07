#pragma once
#include "SeCore/Common/SePtr.h"
#include "CurrentKeyFrameState.h"
#include "JumboMapWeaponIcon.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SecondaryScreenManager.h"

class Racer;
class SE_RTTI;
class SeAttribute;
class SeMenu;
class WeaponCamera;
class WiiURearViewCamera;

// base SecondaryScreenManager::TouchCallback at +0x80
class JumboMapHUD : public SeInstanceNode, public SecondaryScreenManager::TouchCallback
{
public:
    virtual ~JumboMapHUD(); // 0x00404140
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x006A57B0
    virtual int OnScheduledForDeletion() override; // 0x006A5320
    virtual void OnDelete() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x006A45B0
    virtual int OnCreatedObjectFromFile() override; // 0x00685830
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403FD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403FD0
    virtual SeManagerBase * GetManager() const override; // 0x00403FE0
    virtual int GetManagerListVisible() override; // 0x00404000
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00404010
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00404020
    virtual void OnRemovedFromGraph() override; // 0x006A5CD0
    virtual void OnAddedToGraph() override; // 0x006A5A80

    void SetMapRect(float, float, float, float);
    void UpdateMarkerEffect(int index, Racer *racer, CurrentKeyFrameState *state);  // 0x006A42B0
    virtual void OnTouch(unsigned int object, float x, float y, int touchEvent) override;
    void SetViewMatrix(const SlSimdMath::SlMatrix4 &matrix);  // 0x00667660
    static SE_RTTI m_SE_RTTI;  // 0x00EB2538

    JumboMapHUD();  // 0x00404030
    // ~JumboMapHUD();  // 0x004040B0
    // SetViewMatrix(const SlSimdMath::SlMatrix4&);  // 0x00667660
    // SetMapRect(float, float, float, float);  // 0x006676A0
    void InitPlacingDisplay();  // 0x006A35C0 [scored]
    void UpdatePlacingOrder();  // 0x006A3730 [const]
    void UpdatePlayerHiLight();  // 0x006A3AB0
    int GetWeaponTextureHash(int);  // 0x006A3BB0 [const]
    void UpdateWeaponMarkers();  // 0x006A3CA0 [scored]
    // UpdateMarkerEffect(int, Racer*, CurrentKeyFrameState*);  // 0x006A42B0
    void AddTouchObjects();  // 0x006A4470 [fp-callees]
    bool CameraWindowIsOn();  // 0x006A44D0
    bool CameraWindowIsOff();  // 0x006A44E0
    int RearViewWindowIsOn();  // 0x006A44F0
    int RearViewWindowIsOff();  // 0x006A4500
    void StartTeleport();  // 0x006A4510 [fp-callees]
    void StopTeleport();  // 0x006A4570 [scored]
    void UpdatePlacingWeapons();  // 0x006A4730
    void UpdateRacerMarkers();  // 0x006A47E0
    void CameraWindowOn();  // 0x006A4F40
    void CameraWindowOff();  // 0x006A4F80 [scored]
    void RearViewWindowOn();  // 0x006A4FC0
    void RearViewWindowOff();  // 0x006A5000
    void UpdateHUD(bool);  // 0x006A5040
    void TimeToDie();  // 0x006A5BA0 [scored]

    SePtr<WeaponCamera > m_weaponCamera; // +0x84
    SePtr<WiiURearViewCamera > m_rearViewCamera; // +0x8C
    int m_placingsMade; // +0x94
    Racer * m_pRacer; // +0x98
    float m_width; // +0x9C
    float m_height; // +0xA0
    float m_viewSize; // +0xA4
    float m_mapX; // +0xA8
    float m_mapY; // +0xAC
    float m_mapWidth; // +0xB0
    float m_mapHeight; // +0xB4
    int m_shown; // +0xB8
    unsigned int m_wholeMap; // +0xBC
    SlSimdMath::SlMatrix4 m_mapCamera; // +0xC0
    unsigned int m_numWeaponIcons; // +0x100
    int m_cameraWindow; // +0x104
    int m_rearViewWindow; // +0x108
    int m_teleport; // +0x10C
    int m_selectedMarker; // +0x110
    JumboMapWeaponIcon m_weaponIcons[22]; // +0x120
};

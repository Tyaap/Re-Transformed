#pragma once
#include "WeaponPodManagerSetup.h"
#include "SeParticle/Common/SeParticleCloner.h"
#include "ItemAllocation.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "WeaponPodManagerTypes.h"
#include "SeCore/Common/SeManagerBase.h"

class Racer;
class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlXMLAttribute;

class WeaponPodManager : public SeManagerBase
{
public:
    virtual ~WeaponPodManager(); // 0x0048E5F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0048E910
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x0048E920
    virtual int OnReset() override; // 0x0066F540
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0048E450
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0048E450
    virtual SeManagerBase * GetManager() const override; // 0x0048E460
    virtual int GetManagerListVisible() override; // 0x0048E480
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0048E490
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0048E4A0
    virtual int OnOpen() override; // 0x0048E8A0
    virtual void OnPostManagersInitialised() override; // 0x0048E8E0
    virtual void OnDeleteObjects() override; // 0x0048E900
    virtual void OnClose() override; // 0x0075B850
    virtual int OnDump() override; // 0x0066F550

    static WeaponPodManagerSetup m_Setup;  // 0x00BC1C38
    void UpdateFirstPlaceAttackCheck();
    int CheckAwardFirstPlaceAttack(Racer *);
    int CheckAwardAllStar(Racer *);
    int GetNextWeaponForPlayer(Racer *, unsigned int &);
    SePtr<SeDefinitionNode > GetDefinitionNode() const;
    static WeaponPodManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3DC
    static SE_RTTI m_SE_RTTI;  // 0x00EB5730

    WeaponPodManager();  // 0x0048E4B0
    // ~WeaponPodManager();  // 0x0048E6A0
    void ClearParticleClones();  // 0x0048E7E0
    static void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x0048E7F0
    void Restart();  // 0x0048EA30
    // UpdateFirstPlaceAttackCheck();  // 0x0048EA60
    // CheckAwardFirstPlaceAttack(Racer*);  // 0x0048EB50
    // CheckAwardAllStar(Racer*);  // 0x0048ECE0
    // GetNextWeaponForPlayer(Racer*, unsigned int&);  // 0x0048ED90
    // GetDefinitionNode() const;  // 0x006D1900

    unsigned char m_hasUpdated; // +0xD0
    WeaponPodNodeRefs m_unknownD4; // +0xD4
    WeaponPodNodeRefs m_unknownE8; // +0xE8
    ItemAllocation m_itemAllocation; // +0xFC
    unsigned int m_noPickups; // +0xB08
    SePtr<WeaponPodDefinitionNode > m_pDefinitionNode; // +0xB0C
    DynamicWeaponPodList m_dynamicPods; // +0xB14
    float m_firstPlaceTime; // +0xB20
    int m_firstPlaceRacer; // +0xB24
    float m_allStarCooldown; // +0xB28
    SeParticleCloner * m_pParticleCloner; // +0xB2C
};

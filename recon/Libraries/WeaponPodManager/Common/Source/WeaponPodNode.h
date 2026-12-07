#pragma once
#include "Libraries/WeaponPodManager/Common/Source/PickupBehaviour_WeaponPod.h"

class WeaponPodInstanceNode;

class PickupBehaviour_SuperWeaponPod : public PickupBehaviour_WeaponPod
{
public:
    virtual ~PickupBehaviour_SuperWeaponPod() {} // 0x00492F20
    virtual char * GetIdleAnimName() const override; // 0x0048F280
    virtual char * GetHitAnimName() const override; // 0x0048F290

    explicit PickupBehaviour_SuperWeaponPod(WeaponPodInstanceNode *pod) : PickupBehaviour_WeaponPod(pod) {}
};

#include "SlPhysics/Common/SlCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SlCollisionResultInfo;

class WeaponPodCollisionListener : public SlCollisionListener
{
public:
    virtual void OnAddResult(const SlCollisionResultInfo&) override; // 0x00491890

    WeaponPodCollisionListener();

    SeWeakPtr<WeaponPodInstanceNode > m_pPod; // +0x8
};

#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class WeaponPodDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~WeaponPodDefinitionNode(); // 0x0048F000
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0048F3F0
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0048EFA0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0048EFA0
    virtual SeManagerBase * GetManager() const override; // 0x0048EFB0
    virtual int GetManagerListVisible() override; // 0x0048EFD0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0048EFE0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0048EFF0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0048F310

    static SE_RTTI m_SE_RTTI;  // 0x00EBE828

    WeaponPodDefinitionNode();  // 0x0048F2A0

    unsigned int m_unknownD0; // +0xD0
    unsigned int m_sendChildMessages; // +0xD4
    float m_respawnTime; // +0xD8
    float m_boxWidth; // +0xDC
    float m_boxHeight; // +0xE0
    float m_boxDepth; // +0xE4
    SlSimdMath::SlVector4 m_modelOffset; // +0xF0
};

class NavRacingLineTracker;
class PickupBehaviour;
class Racer;
class SeManagerBase;
class SlBody;
class SlCollShapeBox;
class SlCollisionPhantom;

// Guessed: the names (behaviour). A weapon pod in m_state (names kept from the old file-local consts).
enum WeaponPodState
{
    WeaponPodState_Off = 0,
    WeaponPodState_Waiting = 1,  // enabled, for a racer to take
    WeaponPodState_Attracted = 2,  // pulled to a magnetic racer
    WeaponPodState_Collected = 3,  // OnPickedUp
};

class WeaponPodInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~WeaponPodInstanceNode(); // 0x0048F8F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004906F0
    virtual int OnCreate() override; // 0x0048F9C0
    virtual int OnScheduledForDeletion() override; // 0x0048FCE0
    virtual void OnDelete() override; // 0x0048FD90
    virtual void OnUpdate() override; // 0x0048FED0
    virtual int OnReset() override; // 0x004913C0
    virtual int OnPostLoadResolve() override; // 0x00490A30
    virtual int OnCreatedObjectFromFile() override; // 0x00490F50
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0048F040
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0048F040
    virtual SeManagerBase * GetManager() const override; // 0x0048F050
    virtual int GetManagerListVisible() override; // 0x0048F070
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0048F080
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0048F090
    virtual void OnActivateUpdate() override; // 0x00491250
    virtual void OnDeactivateUpdate() override; // 0x004912D0
    virtual void OnUpdateWorldTransform() override; // 0x00491080

    typedef int (*PickupCallback)(WeaponPodInstanceNode *, Racer *);
    typedef void (*PickedUpCallback)(WeaponPodInstanceNode *);
    static SE_RTTI m_SE_RTTI;  // 0x00E9D2C8

    WeaponPodInstanceNode();  // 0x0048F760
    // ~WeaponPodInstanceNode();  // 0x0048F930
    int CreateLightColumnParticles();  // 0x0048FC80 [file-fp]
    void UpdatePhantomPosition();  // 0x0048FE50
    void DoPhantomCheck();  // 0x0048FEB0
    void UpdateRespawnTimer(float);  // 0x00490290
    void ResolveCollision(const SlBody*);  // 0x004902D0
    void OnCollision(Racer&);  // 0x00490390
    void OnPickedUp(Racer*, unsigned long long);  // 0x00490620
    int IsAnimationPlaying();  // 0x00490B40
    void PlayAnimation(const char*, unsigned int);  // 0x00490C90
    void StopAnimations();  // 0x00490E20
    void BeginAttract(Racer*);  // 0x00491090
    void UpdateAttract(const SlSimdMath::SlMatrix4&);  // 0x004910D0 [file-fp]
    void EndAttract();  // 0x004911A0 [file-fp]
    void OnBeginAttract(Racer*);  // 0x004911E0
    void OnEndAttract();  // 0x00491210
    int IsAttractable() const;  // 0x00491350
    int IsAllStarCoin() const;  // 0x00491370
    void SetWeaponPodHash(unsigned int);  // 0x00491380
    int IsSuperWeaponPod() const;  // 0x00491470
    void SetBoxSize(const SlSimdMath::SlVector4&);  // 0x00491480
    void Enable();  // 0x004914A0 [file-fp]
    void Disable();  // 0x004914F0 [fp-callees]
    void InitialisePickupBehaviour();  // 0x00491540
    int CanRacerPickMeUp(Racer*);  // 0x00491600

    float m_podColourRed; // +0x160
    float m_podColourGreen; // +0x164
    float m_podColourBlue; // +0x168
    unsigned int m_unknown16C; // +0x16C
    unsigned int m_typeHash; // +0x170
    unsigned int m_superPod; // +0x174
    PickupCallback m_pPickupCallback; // +0x178
    WeaponPodState m_state; // +0x17C
    PickedUpCallback m_pPickedUpCallback; // +0x180
    float m_respawnDelay; // +0x184
    SePtr<SeInstanceTransformNode > m_lightColumn; // +0x188
    SlSimdMath::SlVector4 m_halfSize; // +0x190
    char m_unknown1A0[0x40];
    SeWeakPtr<SlCollShapeBox > m_pBox; // +0x1E0
    float m_respawnTime; // +0x1E8
    float m_activateDelay; // +0x1EC
    char m_unknown1F0[0x20];
    SeWeakPtr<SlCollisionPhantom > m_pPhantom; // +0x210
    int m_respawning; // +0x218
    char m_unknown21C[0x134];
    WeaponPodCollisionListener m_listener; // +0x350
    SeWeakPtr<NavRacingLineTracker > m_pTracker; // +0x360
    SeWeakPtr<Racer > m_pAttractRacer; // +0x368
    int m_navObjectType; // +0x370
    unsigned int m_pickupMask; // +0x374
    SeWeakPtr<PickupBehaviour > m_pBehaviour; // +0x378
};

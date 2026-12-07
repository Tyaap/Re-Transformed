#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomTypes.h"

class Racer;
class Track;
class TriggerPhantomInstanceNode;

int TriggerPhantomInstanceNode_GetFirstRacerIndexInMask(const TriggerPhantomInstanceNode* phantom);  // 0x0044FF80
Track* TriggerPhantom_GetRaceTrack();         // 0x004525C0
int Racer_IsRemoteRacer(const Racer* racer);  // 0x00451C80

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class CameraShakeParamsDef : public SeDefinitionNode
{
public:
    virtual ~CameraShakeParamsDef(); // 0x00451BC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00451C30
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00451C30
    virtual SeManagerBase * GetManager() const override; // 0x00451C00
    virtual int GetManagerListVisible() override; // 0x00451C20
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00451C40
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00451C50
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00450E20

    static SE_RTTI m_SE_RTTI;  // 0x00EA3550
};

class SeManagerBase;

class CameraShakeParamsInstance : public SeInstanceNode
{
public:
    virtual ~CameraShakeParamsInstance(); // 0x00451D50
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00450380
    virtual void OnTrigger() override; // 0x00450D80
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00451DC0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00451DC0
    virtual SeManagerBase * GetManager() const override; // 0x00451D90
    virtual int GetManagerListVisible() override; // 0x00451DB0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00451DD0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00451DE0

    CameraShakeParamsInstance() { m_unknownC8 = 0; m_unknownCC = 0; }  // inlined into the create helpers (vptr 0x00AAA3F4 stored there)
    static SE_RTTI m_SE_RTTI;  // 0x00EA58F8

    SlCameraComponentImpactDef m_params; // +0x80
    unsigned int m_unknownC8; // +0xC8
    unsigned int m_unknownCC; // +0xCC
};

class SlCollisionResultInfo;

class TriggerPhantomCollisionListener : public SlCollisionListener
{
public:
    virtual ~TriggerPhantomCollisionListener() {} // 0x008A12D0
    virtual void OnAddResult(const SlCollisionResultInfo&) override; // 0x00450200

    TriggerPhantomCollisionListener() {}

    // ~TriggerPhantomCollisionListener();  // 0x0044E380

    SeWeakPtr<TriggerPhantomInstanceNode > m_pObject; // +0x8
};

// Guessed: the type name; the shapes are g_TriggerPhantom_ShapeNames. A trigger phantom's shape, in the
// definition's m_shape and the instance's m_kind.
enum eTriggerPhantomShape
{
	eTriggerPhantomShape_Sphere = 0,
	eTriggerPhantomShape_Box = 1,
	eTriggerPhantomShape_CylinderX = 2,
	eTriggerPhantomShape_CylinderY = 3,
	eTriggerPhantomShape_CylinderZ = 4
};

class TriggerPhantomDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~TriggerPhantomDefinitionNode(); // 0x00452A80
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044DD80
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00452AF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00452AF0
    virtual SeManagerBase * GetManager() const override; // 0x00452AC0
    virtual int GetManagerListVisible() override; // 0x00452AE0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00452B00
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00452B10
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0044DC90

    static SE_RTTI m_SE_RTTI;  // 0x00EA0BC8

    TriggerPhantomDefinitionNode();  // 0x0044DC50

    float m_widthRadius; // +0xD0
    float m_height; // +0xD4
    float m_depth; // +0xD8
    unsigned int m_shape; // +0xDC
    unsigned int m_sendChildMessages; // +0xE0
};

class CameoObjectInstanceNode;
class NavRacingLineTracker;
class SlCollShape;
class SlCollisionPhantom;
class WeaponObject;

class TriggerPhantomInstanceNode : public SeInstanceTransformNode
{
public:
    // m_flags; the names of the attribute bits from RegisterAttributes (Trigger_Car .. Trigger_OncePerRacer).
    // Guessed: PredictionPending (set while a predicted trigger waits) and CheckingPairs (set while
    // TriggerPhantomManager re-checks the pairs; the listener acts only then).
    enum
    {
        kFlag_Car = 0x1,
        kFlag_Boat = 0x2,
        kFlag_Plane = 0x4,
        kFlag_Weapon = 0x8,
        kFlag_OnLoad = 0x20,
        kFlag_Prediction = 0x40,
        kFlag_PredictionPending = 0x80,
        kFlag_HasJumboMap = 0x100,
        kFlag_OncePerRacer = 0x200,
        kFlag_CheckingPairs = 0x200000
    };

    // m_racerHitMask: racer i sets bit i, a weapon of racer i bit i + kHitMask_WeaponShift (Guessed: the names)
    enum
    {
        kHitMask_WeaponShift = 0x10,
        kHitMask_Weapons = 0xFFFF0000
    };

    // m_leaderCondition values; enumerator names from the Leader attribute enum strings ("N/A", "Leader",
    // "Leading Human", "Leading AI", "Leading Local"), type name guessed
    enum ELeaderCondition
    {
        Leader_NA, Leader_Leader, Leader_LeadingHuman, Leader_LeadingAI, Leader_LeadingLocal
    };
    virtual ~TriggerPhantomInstanceNode(); // 0x0044E340
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044EE90
    virtual int OnCreate() override; // 0x0044E420
    virtual int OnScheduledForDeletion() override; // 0x0044F960
    virtual void OnDelete() override; // 0x0044E4D0
    virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x0044E4A0
    virtual void OnUpdate() override; // 0x0044E900
    virtual int OnReset() override; // 0x0044FFB0
    virtual int OnPostLoadResolve() override; // 0x0044FA10
    virtual int OnCreatedObjectFromFile() override; // 0x0044F8B0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00451760
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00451760
    virtual SeManagerBase * GetManager() const override; // 0x00451740
    virtual int GetManagerListVisible() override; // 0x00451730
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00451720
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00451710
    virtual void OnActivateUpdate() override; // 0x00450330
    virtual void OnDeactivateUpdate() override; // 0x00450360
    virtual void OnUpdateWorldTransform() override; // 0x00450F00

    static SE_RTTI m_SE_RTTI;  // 0x00EB3380
    void SendMessagesToRacer(Racer *racer);  // no PC copy

    TriggerPhantomInstanceNode();  // 0x0044E0A0
    // ~TriggerPhantomInstanceNode();  // 0x0044E390
    void SetupShape();  // 0x0044E620
    void UpdateShape(unsigned int);  // 0x0044E750
    void UpdateRacingLineTracker(unsigned int);  // 0x0044E910
    void SendMessageToRacer(Racer*);  // 0x0044EC00
    void SendTransformMessages(Racer*);  // 0x0044FB90
    void UdpatePrediction();  // 0x0044FD40
    void ReallySendMessage(Racer*);  // 0x0044FE40
    void HandleWeaponCollision(WeaponObject*);  // 0x0044FEC0
    int ContainsMessageHash(unsigned int) const;  // 0x0044FF30
    int GetFirstRacerIndexInHitMask();  // 0x0044FF50
    void SetupNavObject();  // 0x00450000
    unsigned int AttachBoostPadParticleSystems();  // 0x00450F30
    unsigned int AttachPursuitHeartParticleSystems();  // 0x004511E0
    int ForceActivation(unsigned int);  // 0x00451400
    bool CanRacerTriggerMe(Racer*);  // 0x004514B0

    unsigned int m_messageHashes[8]; // +0x160
    int m_lapEnabled[4]; // +0x180
    SeWeakPtr<SlCollisionPhantom > m_pPhantom; // +0x190
    unsigned int m_triggeredRacers; // +0x198
    unsigned int m_allowedRacers; // +0x19C
    CameoObjectInstanceNode * m_pCameo; // +0x1A0
    char m_unknown1A4[0x128];
    union { int m_attached; TriggerPhantomAttachedFlags m_attachedBits; }; // +0x2CC
    SeWeakPtr<SlCollShape > m_pShape; // +0x2D0
    unsigned int m_kind; // +0x2D8
    unsigned int m_racerHitMask; // +0x2DC
    unsigned int m_previousRacerHitMask; // +0x2E0
    TriggerPhantomCollisionListener m_listener; // +0x2E4
    SePtr<SeNodeBase > m_links[8]; // +0x2F4
    unsigned int m_linkUids[8]; // +0x334
    int m_leaderCondition; // +0x354
    int m_numActivations; // +0x358
    unsigned int m_flags; // +0x35C
    SeWeakPtr<NavRacingLineTracker > m_pTracker; // +0x360
    int m_predictionFound; // +0x368
    float m_predictionTime; // +0x36C
    SePtr<SeNodeBase > m_pPrediction; // +0x370
    SeWeakPtr<NavRacingLineTracker > m_pPredictionTarget; // +0x378
};
SePtr<SeGraphNode > SeGraphNode_FindFirstEntityChild(const SeGraphNode* node);

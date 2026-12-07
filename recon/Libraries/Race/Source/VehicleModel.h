#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColour.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/RacingGame/sWheelForkBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

namespace SlSimdMath { class SlVector4; }

// Swingarm / Wishbone / DoubleForkBase are the mount strings of the vehicle setup; Guessed: None, Type3 and the enum name. How a wheel record's position node follows its ray, in m_mount.
enum WheelMount
{
    WheelMount_None = 0,  // moved to the hit in its rest frame (any other mount too)
    WheelMount_Swingarm = 1,  // "Swingarm": swung about its x axis
    WheelMount_Wishbone = 2,  // "Wishbone": swung about its z axis, its strut turned back
    WheelMount_Type3 = 3,  // (hash 0x2EBD8896): swung about its x axis
    WheelMount_DoubleForkBase = 4,  // "DoubleForkBase": between two wheels' hits, rolled to their line
};

class sWheel
{
public:
    sWheel();  // 0x007B70D0
    ~sWheel();  // 0x007B7150

    WheelMount m_mount; // +0x0
    SePtr<SeInstanceTransformNode > m_pRollNode; // +0x4
    SePtr<SeInstanceTransformNode > m_pTurnNode; // +0xC
    SePtr<SeInstanceTransformNode > m_pPositionNode; // +0x14
    SePtr<SeInstanceTransformNode > m_pReferenceNode; // +0x1C
    ::sWheelForkBase m_fork0; // +0x30
    ::sWheelForkBase m_fork1; // +0x70
    SlSimdMath::SlMatrix4 m_rollInReference; // +0xB0
    SlSimdMath::SlMatrix4 m_positionInReference; // +0xF0
    SlSimdMath::SlMatrix4 m_restLocal; // +0x130
    SlSimdMath::SlMatrix4 m_rollInTurn; // +0x170
    SlSimdMath::SlVector4 m_rollOffset; // +0x1B0
    SlSimdMath::SlVector4 m_skidPoint; // +0x1C0
    float m_turn; // +0x1D0
    unsigned int m_ray; // +0x1D4
    SlCollisionRayCastResult m_rayResults[5]; // +0x1E0
    float m_minRayFraction; // +0x460
    float m_tyreOffset; // +0x464
};

#include "Libraries/Race/Source/RacingGame/sWaterProps.h"
#include "Libraries/Race/Source/RacingGame/sRudders.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "SeResource/Common/SeFile.h"
#include "Libraries/Race/Source/RacingGame/AnimationProcNode.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"

class SeInstanceTransformNode;

class VehicleMaterial
{
public:
    VehicleMaterial();  // 0x007B6F20
    ~VehicleMaterial();  // 0x007B6FC0
    SlResPtr<SlMaterial2> FindMaterial(SeInstanceTransformNode*, const char*);  // 0x007B9F30

    const char * m_name; // +0x0
    SlColour< 2, 1, 0, 3 > m_colour; // +0x4
    float m_boost; // +0x8
    float m_level; // +0xC
    unsigned int m_slot; // +0x10
    unsigned int m_offset; // +0x14
    SlResPtr<SlMaterial2 > m_pMaterial; // +0x18
};

#include <vector>
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"

class SeGraphNode;

class AnimationProcNode;
class Animator;
class BallOnChain;
class CarTyreMarks;
class Racer;
class RacerAnimParams;
class RacerCollisionListener;
class RacerInfo;
class SlBody;
class VehicleShadow;
class sAnimStateInfo;

class VehicleModel
{
public:
    // m_lightState (UpdateBrakeLights): off, the brake or reverse colour lit, fading out, flashing. Guessed: the names.
    enum
    {
        kLight_Off = 0,
        kLight_Brake = 1,
        kLight_Reverse = 2,
        kLight_FadeOut = 3,
        kLight_Flash = 4
    };

    void ResetRotations();  // 0x007B2370
    void OnPostIntegrate(float);  // 0x007B2440
    void resetSkidMarks();  // 0x007B2470
    void UpdateShadow();  // 0x007B2520
    void GetPivotOffset(SlSimdMath::SlVector4&);  // 0x007B2550
    void RemoveFromWorld();  // 0x007B2660
    void SetLinVelocity(const SlSimdMath::SlVector4&);  // 0x007B2750
    void ResetAtTransform(const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4&, unsigned int, unsigned int);  // 0x007B27D0 [scored]
    void OnUpdateVehicleMaterials(SlRenderContext&, void*);  // 0x007B2B00
    void OnUpdateTankTrackMaterials(SlRenderContext&, void*);  // 0x007B2C20
    void SynchronisedUpdate();  // 0x007B2F50
    SlBody * CreatePhysicsBody(::eVehicleTypes, Racer*);  // 0x007B2F80
    void Enable(unsigned int, unsigned int);  // 0x007B31C0
    void Disable(unsigned int, unsigned int);  // 0x007B3280
    void UpdateSkidMarks(float);  // 0x007B3340
    void AddToWorld(SeInstanceNode*);  // 0x007B3B90
    void UpdateWheelRoll(float);  // 0x007B3DC0
    void UpdateWheelTurn(float);  // 0x007B3F50
    void UpdateWheelPosition(float);  // 0x007B44D0
    void UpdateRudderPositions(float);  // 0x007B6040
    void UpdateThrusterPositions(float);  // 0x007B67D0
    void UpdatePropPositions(float);  // 0x007B6AC0
    void UpdateWheelPositions(float);  // 0x007B6E00
    void SetTransform(const SlSimdMath::SlMatrix4&);  // 0x007B6E50
    void UpdateTankTracks(float);  // 0x007B7220
    void UpdateBrakeLights(float);  // 0x007B7290 [scored]
    VehicleModel();  // 0x007B74A0
    void Update(float);  // 0x007B78A0
    void SetupModel(::eVehicleTypes, RacerInfo*, const char*);  // 0x007B78F0
    void CleanupProcNodes();  // 0x007B9660
    void OnSetRegionLogo(SlRenderContext&, void*);  // 0x007B96E0
    void Destroy();  // 0x007BA2F0
    void AddProcNode(const char*, AnimationProcNode::eAxis, AnimationProcNode::eInput, void*);  // 0x007BA780
    void OnCreateVehicleMaterial(SlRenderContext&, void*);  // 0x007BA9A0 [fp-callees]
    void OnCreateTankTrackMaterial(SlRenderContext&, void*);  // 0x007BAAB0
    ~VehicleModel();  // 0x007BABC0
    void Create(Racer*, ::eVehicleTypes, SeFile*, ::sAnimStateInfo*, RacerAnimParams*, RacerInfo*);  // 0x007BAD80

    Racer * m_pRacer; // +0x0
    int m_type; // +0x4
    SePtr<SeInstanceTransformNode > m_pEntity; // +0x8
    SePtr<SeInstanceTransformNode > m_pTransformNode; // +0x10
    SePtr<SeInstanceTransformNode > m_pBodyLocator; // +0x18
    SePtr<SeInstanceLocatorNode > m_pPivot; // +0x20
    SePtr<SeGraphNode > m_pBodyNode; // +0x28
    SePtr<SeFile > m_pFile; // +0x30
    SlBody * m_pBody; // +0x38
    CarTyreMarks * m_pTyreMarks; // +0x3C
    Animator * m_pAnimator; // +0x40
    RacerCollisionListener * m_pListener; // +0x44
    ::std::vector<AnimationProcNode * > m_parts; // +0x48
    VehicleShadow * m_pShadow; // +0x58
    int m_hasFrontForks; // +0x5C
    SlSimdMath::SlMatrix4 m_shadowMatrix; // +0x60
    BallOnChain * m_pBalls[2]; // +0xA0
    SlCollisionRayGroup m_rayGroup; // +0xB0
    ::sWheel m_wheels[10]; // +0x280
    ::sWaterProps m_props[4]; // +0x2EE0
    ::sRudders m_rudders[4]; // +0x2F20
    ::sRudders m_wingFlaps[4]; // +0x2F60
    ::sRudders m_thrusters[4]; // +0x2FA0
    VehicleMaterial m_lightMaterial; // +0x2FE0
    SlColour< 2, 1, 0, 3 > m_brakeColour; // +0x2FFC
    SlColour< 2, 1, 0, 3 > m_reverseColour; // +0x3000
    VehicleMaterial m_trackMaterial; // +0x3004
    float m_unknown3020; // +0x3020
    float m_trackScroll; // +0x3024
    float m_lightLevel; // +0x3028
    float m_lightFlash; // +0x302C
    int m_lightState; // +0x3030
    int m_shown; // +0x3034
    unsigned int m_alternate; // +0x3038
};

void VehicleModel_ResetTransformsToDefinition(SePtr<SeGraphNode> node);  // 0x007B36A0
SeGraphNode* FindLocator(SePtr<SeGraphNode> node, const char* text);   // 0x007B39D0

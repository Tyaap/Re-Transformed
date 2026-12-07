#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "Libraries/Race/Source/Race_GameTypeRace.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"

class SeAudio_Wwise_Event_InstanceNode;
class SeInstanceTransformNode;
class TriggerPhantomInstanceNode;

// Guessed: names (PoolObjectEntry::m_state; 0 before the first spawn)
enum PoolObjectState
{
    PoolObjectState_None,
    PoolObjectState_Free,
    PoolObjectState_InUse
};

class PoolObjectEntry
{
public:
    PoolObjectEntry();  // 0x00763AF0
    ~PoolObjectEntry();  // 0x00763BA0

    GameEffectAnimation m_animation; // +0x0
    SePtr<SeInstanceTransformNode> m_pEffectNode; // +0x210
    SePtr<TriggerPhantomInstanceNode> m_node218; // +0x218
    PoolObjectState m_state; // +0x220
    unsigned int m_unknown224; // +0x224
    SePtr<SeAudio_Wwise_Event_InstanceNode > m_pAudio; // +0x228
};

class NavRacingLineLocation;
class RacePosition;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeTrackBase : public Race_GameTypeRace
{
public:
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00763360
    virtual void ModeUpdate(float) override; // 0x0068CB30

    int GetLeaderCurrentLap();  // 0x007633D0
    bool GetTrackBeyondRacer(unsigned int, float, NavRacingLineLocation&, SlSimdMath::SlVector4&);  // 0x00763400 [scored]
    int GetRacerLaunchedWeapon(TriggerPhantomInstanceNode*);  // 0x007634B0
    bool IsPlayerBoosting(unsigned int);  // 0x007634D0
    SlSimdMath::SlMatrix4A GetTrackIntersect(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x00763510 [scored]
    Race_GameTypeTrackBase();  // 0x00763850 [vtable-ref]

    char m_gameOverSent; // +0x110
    SlQuickRand32 m_random; // +0x114
};

// Base class given by hand (docs/Overrides.csv).
class GameTypeRace_Trigger : public PoolObjectEntry
{
public:
    void SetupPhantom(int id, unsigned int definition, unsigned int message, int numActivations, unsigned int link);
    void SetObjectMatrix(SlSimdMath::SlMatrix4 &matrix) { SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_node.Get()); if (node == 0) { return; } node->SignalDirty(); node->m_bLocalChanged = 1; SlSimdMath::CopyMatrix(node->m_local, matrix); }  // 0x00763880, a header inline
    // SetObjectMatrix(SlSimdMath::SlMatrix4&);  // 0x00763880
    // SetupPhantom(int, unsigned int, unsigned int, int, unsigned int);  // 0x007638F0
    GameTypeRace_Trigger();  // 0x00763C60
    ~GameTypeRace_Trigger();  // 0x00763D30

    GameEffectParticleSystem m_particles; // +0x230
    SePtr<SeInstanceTransformNode > m_node; // +0x310
    SePtr<TriggerPhantomInstanceNode > m_phantom; // +0x318
    SlSimdMath::SlMatrix4 m_matrix; // +0x320
    SlSimdMath::SlVector4 m_strength; // +0x360
    unsigned char m_visible; // +0x370
    unsigned char m_unknown371; // +0x371
    unsigned char m_unknown372; // +0x372
    unsigned char m_unknown373; // +0x373
    int m_poolDelay; // +0x374
    int m_playState; // +0x378
    unsigned int m_unknown37C; // +0x37C
    float m_timeLeft; // +0x380
    int m_target; // +0x384
    NavRacingLineTracker m_tracker; // +0x390
};

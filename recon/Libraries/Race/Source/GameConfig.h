#pragma once
#include "SlCore/Common/SlStringT.h"
#include "vector"
#include "EControlTypes.h"
#include "EReplayMode.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"

class RacerInfo;
class TrackInfo;

class GameConfig
{
public:
    void CompleteGrid(::std::vector<SlStringT<char> > &);
    GameConfig();
    void Reset();  // 0x006A5CE0
    int SetEventInfo(const SlStringT<char>&);  // 0x006A5DD0 [callgraph3]
    int SetEventInfo(unsigned int);  // 0x006A5E00
    void SetReplayMode(EReplayMode);  // 0x006A5E30
    int IsAllAI();  // 0x006A5E40
    // GameConfig();  // 0x006A5E90
    void AddCar(const SlStringT<char>&, EControlTypes, unsigned int);  // 0x006A6880 [callgraph2]
    void AddCar(unsigned int, EControlTypes, unsigned int);  // 0x006A6B80 [callgraph3]
    void AddTrack(const SlStringT<char>&, bool);  // 0x006A6CD0
    void AddTrack(unsigned int, bool);  // 0x006A6E00
    void CompleteGrid();  // 0x006A6EF0
    // CompleteGrid(std::vector<SlStringT<char>>&);  // 0x006A6FE0

    EventInfo * m_pEvent; // +0x0
    TrackInfo * m_pTrack; // +0x4
    int m_numCars; // +0x8
    int m_numAI; // +0xC
    char m_unknown10[0x4];
    int m_numLocal; // +0x14
    int m_secondaryScreenUser; // +0x18
    int m_mirrored; // +0x1C
    RacerInfo * m_pRacerInfo[10]; // +0x20
    int m_driverTypes[10]; // +0x48
    unsigned int m_carFlags[10]; // +0x70
    int m_teams[10]; // +0x98
    int m_numLapsOverride; // +0xC0
    int m_limit; // +0xC4
    int m_missing; // +0xC8
    unsigned int m_games[4]; // +0xCC
    unsigned int m_game; // +0xDC
    int m_startValue; // +0xE0
    int m_difficulty; // +0xE4
    int m_aiDifficulty; // +0xE8
    int m_useTrackGames; // +0xEC
    int m_forceRaceComplete; // +0xF0
    int m_debugOneLapRace; // +0xF4
    int m_allEventsSucceed; // +0xF8
    int m_debugFruitMachineAward; // +0xFC
    int m_forcedPlayerPosition; // +0x100
    float m_unknown104; // +0x104
    int m_testAllStarPower; // +0x108
    int m_forceSplitScreenFiles; // +0x10C
    int m_splitScreenRender; // +0x110
    EReplayMode m_replayMode; // +0x114
};

extern GameConfig g_GameConfig;  // 0x00BC7430
inline bool GameConfig_IsApprovalsViewerEvent() { const EventInfo* const event = g_GameConfig.m_pEvent; bool result = false; if (event != 0) { result = event->m_nameHash == HASH_ApprovalsViewer; } return result; };  // 0x006A7460, a header inline (SumoHash("ApprovalsViewer"))

class Column;
class RacerSetupOverrides;
class WeaponSetup_AllStar;

class RacerInfo
{
public:
    // the mod bits (m_unlockedMods): the default mod, the challenge mod, the four level-up mods, the super mod.
    // Guessed: the names (the records GetModTextureHash shows for each).
    enum
    {
        kMod_Default = 0x01,
        kMod_Challenge = 0x02,
        kMod_LevelUp1 = 0x04,
        kMod_LevelUp2 = 0x08,
        kMod_LevelUp3 = 0x10,
        kMod_LevelUp4 = 0x20,
        kMod_Super = 0x40,
        kMod_All = 0x7F
    };

    ~RacerInfo();  // 0x006A5E70
    // operator=(const RacerInfo&);  // 0x006A5F30
    RacerInfo();  // 0x006A6850
    unsigned int GetMiniMapIcon(int);  // 0x006D9970
    void Populate(Column*);  // 0x006DAEA0

    unsigned int m_hash; // +0x0
    const char * m_pDisplayName; // +0x4
    int m_networkId; // +0x8
    float m_globalScale; // +0xC
    const char * m_pName; // +0x10
    const char * m_pCharacterMayaFile; // +0x14
    const char * m_pCharacter2Name; // +0x18
    const char * m_pCharacter3Name; // +0x1C
    const char * m_pCharacterEntity; // +0x20
    const char * m_pCharacter2Entity; // +0x24
    const char * m_pCharacter3Entity; // +0x28
    const char * m_pCarAnimationFilePrefix; // +0x2C
    const char * m_pBoatAnimationFilePrefix; // +0x30
    const char * m_pPlaneAnimationFilePrefix; // +0x34
    const char * m_pTransformAnimationFilePrefix; // +0x38
    const char * m_pRealAnimationFilePrefix; // +0x3C
    const char * m_pAttachPlayerToCar; // +0x40
    const char * m_pAttachPlayerToBoat; // +0x44
    const char * m_pAttachPlayerToPlane; // +0x48
    const char * m_pAttachPlayerToTransformer; // +0x4C
    const char * m_pAttachVehicleToPlayer; // +0x50
    bool m_useMagicalTransform; // +0x54
    bool m_vitaUseMagicalTransform; // +0x55
    float m_switchVehicleDelay; // +0x58
    float m_shieldCarScale; // +0x5C
    float m_shieldBoatScale; // +0x60
    float m_shieldPlaneScale; // +0x64
    float m_shieldCarOffsetY; // +0x68
    float m_shieldBoatOffsetY; // +0x6C
    float m_shieldPlaneOffsetY; // +0x70
    float m_shieldCarOffsetZ; // +0x74
    float m_shieldBoatOffsetZ; // +0x78
    float m_shieldPlaneOffsetZ; // +0x7C
    int m_markerTextureAircraft; // +0x80
    const char * m_pStruts[10]; // +0x84
    const char * m_pSuspensions[10]; // +0xAC
    const char * m_pSuspensions2[10]; // +0xD4
    const char * m_pWheels[10]; // +0xFC
    unsigned int m_suspensionTypes[10]; // +0x124
    const char * m_pTransformEffect; // +0x14C
    const char * m_pTransformMeshEffectObject; // +0x150
    const char * m_pTransformParticleEffectObjects[3]; // +0x154
    const char * m_pTransformEffectLocator; // +0x160
    const char * m_pCarToPlaneEffect; // +0x164
    const char * m_pPlaneToBoatEffect; // +0x168
    const char * m_pBoatToCarEffect; // +0x16C
    const char * m_pCarToBoatEffect; // +0x170
    const char * m_pBoatToPlaneEffect; // +0x174
    const char * m_pPlaneToCarEffect; // +0x178
    bool m_availableInFrontEnd; // +0x17C
    bool m_availableOnPc; // +0x17D
    bool m_availableOnPs3; // +0x17E
    bool m_availableOnVita; // +0x17F
    bool m_availableOn360; // +0x180
    bool m_availableOnWiiU; // +0x181
    unsigned int m_unlockedMods; // +0x184
    unsigned int m_savedUnlockedMods; // +0x188
    int m_charSelectIconHash; // +0x18C
    int m_charSelectIconGlowHash; // +0x190
    int m_charSelectBigIconHash; // +0x194
    int m_gridOrder; // +0x198
    int m_unlockText; // +0x19C
    int m_charUnlockAudioHash; // +0x1A0
    int m_wTCharIsland; // +0x1A4
    int m_wTCharIslandLocked; // +0x1A8
    int m_imageUnlockHash; // +0x1AC
    int m_imageListHash; // +0x1B0
    const char * m_pRootFEEntity; // +0x1B4
    int m_defaultMod; // +0x1B8
    unsigned int m_challengeMod; // +0x1BC
    unsigned int m_superMod; // +0x1C0
    unsigned int m_levelUpMods[4]; // +0x1C4
    int m_acceleration; // +0x1D4
    int m_accelerationBonus; // +0x1D8
    int m_speed; // +0x1DC
    int m_speedBonus; // +0x1E0
    int m_boost; // +0x1E4
    int m_boostBonus; // +0x1E8
    int m_allStar; // +0x1EC
    int m_allStarBonus; // +0x1F0
    int m_handling; // +0x1F4
    int m_handlingBonus; // +0x1F8
    bool m_unlocked; // +0x1FC
    bool m_savedUnlocked; // +0x1FD
    bool m_played; // +0x1FE
    bool m_savedPlayed; // +0x1FF
    bool m_new; // +0x200
    bool m_savedNew; // +0x201
    int m_progressValue; // +0x204
    int m_savedProgressValue; // +0x208
    SlColour<0, 1, 2, 3> m_colour; // +0x20C
    RacerSetupOverrides * m_pSetupOverrides; // +0x210
    const char * m_pBrakeLightMaterial; // +0x214
    const char * m_pTankTrackMaterial; // +0x218
    float m_brakeColourMultiplier; // +0x21C
    float m_brakeColourRed; // +0x220
    float m_brakeColourGreen; // +0x224
    float m_brakeColourBlue; // +0x228
    int m_finishScreenIcon; // +0x22C
    float m_carPropIdleVelocity; // +0x230
    float m_carPropMaxVelocity; // +0x234
    float m_boatPropIdleVelocity; // +0x238
    float m_boatPropMaxVelocity; // +0x23C
    float m_planePropIdleVelocity; // +0x240
    float m_planePropMaxVelocity; // +0x244
    float m_rudderMaxAngle; // +0x248
    float m_rudderVelocity; // +0x24C
    float m_planeRudderMaxAngle; // +0x250
    float m_planeRudderSpeed; // +0x254
    float m_wingFlapMaxAngle[4]; // +0x258
    float m_wingFlapsSpeed; // +0x268
    float m_thrusterBrakeAngle; // +0x26C
    float m_thrusterRestAngle; // +0x270
    float m_thrusterAccellAngle; // +0x274
    float m_thrusterBoostAngle; // +0x278
    float m_thrusterSpeed; // +0x27C
    unsigned int m_defaultCharacter : 1; unsigned int m_defaultAICharacter : 1; unsigned int m_preOrderCharacter : 1; unsigned int m_e3DemoPlayableCharacter : 1; unsigned int m_e3DemoAICharacter : 1; unsigned int m_dlcPack : 3; unsigned int m_readyForApproval : 1; // +0x280
    float m_allStarEffectColourMulR; // +0x284
    float m_allStarEffectColourMulG; // +0x288
    float m_allStarEffectColourMulB; // +0x28C
    float m_allStarEffectColourMulA; // +0x290
    float m_allStarEffectColourAddR; // +0x294
    float m_allStarEffectColourAddG; // +0x298
    float m_allStarEffectColourAddB; // +0x29C
    float m_allStarEffectColourAddA; // +0x2A0
    SlStringT<char> m_weaponFxDefs[4]; // +0x2A4
    int m_allStarBaseWeaponType; // +0x324
    WeaponSetup_AllStar * m_pAllStar; // +0x328
    int m_allStarCameraHash; // +0x32C
    int m_allStarCameraAnimHash; // +0x330
    int m_allStarAttackAnimHash; // +0x334
    int m_timedDLCYear; // +0x338
    int m_timedDLCMonth; // +0x33C
    int m_timedDLCDay; // +0x340
    int m_hotrodAir; // +0x344
    int m_hotrodCar; // +0x348
    int m_hotrodBoat; // +0x34C
    const char * m_pAudienceChant; // +0x350
    int m_miniMapIconCar; // +0x354
    int m_miniMapIconBoat; // +0x358
    int m_miniMapIconPlane; // +0x35C
};

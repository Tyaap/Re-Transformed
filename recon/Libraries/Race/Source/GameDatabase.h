#pragma once
#include "SlCore/Common/SlStringT.h"
#include "vector"
#include "ScoringSystemSetup.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"
#include "Libraries/Race/Source/iSEngAuSimConfig.h"
#include "Libraries/Race/Source/Frontend/GPEventInfo.h"
#include "SlPhysics/Common/SlCoreDataCurve.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "Libraries/Race/Source/RacingGame/GameCameraChase.h"

#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "Libraries/Race/Source/RacingGame/RacerInputBlendSetup.h"
#include "Libraries/Race/Source/RacerPhysicsOverrides.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/Frontend/WTBaseNodeInfo.h"

// The DLC pack a racer or track comes with (the database column "DLCPack"; 0 none). Known: the values and what
// unlocks each (cGameDatabaseHelpers). Guessed: the names, after those checks.
enum DLCPack
{
	kDLCPack_None = 0,
	kDLCPack_MetalSonicAndOutrun = 1,
	kDLCPack_TimedCharacter = 2,           // IsTimedDLCCharUnlocked
	kDLCPack_DLC3 = 3,
	kDLCPack_DLC4 = 4
};

class RacerHoverSetup
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/RacerHoverSetup_ControlSchemeSetup.inl):
    // Hand-written (docs/Overrides.csv: nested), pasted into RacerHoverSetup's body by the generator.
    // RacerHoverSetup::ControlSchemeSetup (0x58 bytes): the tilt, flick and assist tuning of one control
    // scheme. RacerHoverSetup holds eight of them from +0x48 (its constructor runs this constructor over
    // the array, then sets some entries again); Racer reads [5] or [6] by the active alternative control.
    class ControlSchemeSetup
    {
    public:
    	ControlSchemeSetup();  // 0x006D83C0

    	float m_tiltSteerRange;             // +0x00
    	float m_tiltSteerDeadZone;          // +0x04
    	float m_tiltPitchRange;             // +0x08
    	float m_tiltPitchDeadZone;          // +0x0C
    	float m_planeTiltRudderPower;       // +0x10
    	float m_planeTiltElevatorPower;     // +0x14
    	float m_carTiltControlPower;        // +0x18
    	float m_boatTiltControlPower;       // +0x1C
    	unsigned int m_flickEnabled;        // +0x20 (a flag: BehaviourHuman::UpdateFlicks 0x0083B59D tests it as an integer)
    	float m_sideFlickThreshold;         // +0x24
    	float m_verticalFlickThreshold;     // +0x28
    	float m_flickCrossFraction;         // +0x2C
    	float m_flickRearmFraction;         // +0x30
    	unsigned int m_flickWindowFrames;   // +0x34
    	float m_steerWindowMax;             // +0x38
    	float m_steerRecordTime;            // +0x3C
    	float m_tiltCameraRoll;             // +0x40
    	float m_tiltCameraRollStiffness;    // +0x44
    	float m_tiltCameraRollDamping;      // +0x48
    	float m_tiltCameraRollMaxSpeed;     // +0x4C
    	float m_steerAssist;                // +0x50
    	float m_pilotAidAssist;             // +0x54
    };

    RacerHoverSetup();  // 0x006DA4D0
    // RacerHoverSetup();  // 0x006DA4D0

    unsigned int m_crosshairEnabled; // +0x0
    float m_crosshairDistance; // +0x4
    unsigned int m_unknown8; // +0x8
    unsigned int m_unknownC; // +0xC
    RacerInputBlendSetup m_pitchBlend; // +0x10
    RacerInputBlendSetup m_steerBlend; // +0x2C
    ControlSchemeSetup m_controlSchemes[8]; // +0x48
};

class SlXMLAttribute;

class RacerCameraZoomDelta
{
public:
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D69C0

    float m_velocityBlendDelta; // +0x0
    float m_fovDegs; // +0x4
    float m_distanceOffsetDelta; // +0x8
};

class AllStarWeaponAudioInfo;
class AudioEngCfgInfo;
class BonusXPInfo;
class CharacterAnimationData;
class CharacterReactionAnims;
class CharacterVOInfo;
class CharacterXPInfo;
class EventInfo;
class ExcelData;
class FruitMachineAwardInfo;
class FruitMachineChallengeInfo;
class GPInfo;
class GameCompleteInfo;
class GameInfo;
class HUDSetup;
class PPEventInfo;
class PositionXPInfo;
class RacerCameraSetups;
class RacerInfo;
class RacerModsInfo;
class RacerParams;
class RacerVehicleSetups;
class ResourceList;
class RumbleInfo;
class StickerInfo;
class TrackInfo;
class VehicleAudioInfo;
class VersusCharacterInfo;
class WTChapterInfo;
class WTEventInfo;
class WeaponAudioInfo;
class stFrontEndExposedGlobals;
struct AnnouncerShout;
struct DatabaseGroup;
namespace WeaponFx { class WeaponFxDatabase; }

class GameDatabase
{
public:
    // what a hash cell holds with nothing in it: no HD goal, no unlock, the plain (straight) connector kind.
    // Guessed: the name (no tried string hashes to it).
    enum
    {
        kHash_Empty = 0x6F6EC300
    };

    // Guessed: the names. The load state, in m_CurrentState: GameManager sets Start, UpdateLoading loads the
    // data and versus resources, then the animation resources; CleanUp sets Idle.
    enum
    {
        kLoadState_Idle = 0,
        kLoadState_Start = 1,
        kLoadState_Data = 2,
        kLoadState_Animations = 3,
        kLoadState_Loaded = 4
    };

    static void SetupXMLData(void *data, unsigned int size, const char *name, void (*parse)(SlXMLAttribute *, unsigned int), void (*fallback)(void *));  // 0x006DE910
    static std::vector<DatabaseGroup> m_GroupData;
    static std::vector<VehicleAudioInfo> m_VehicleAudioData;
    static std::vector<WeaponAudioInfo> m_WeaponAudioData;
    static std::vector<AllStarWeaponAudioInfo> m_AllStarWeaponAudio;
    static std::vector<RumbleInfo> m_RumbleData;
    static std::vector<AudioEngCfgInfo> m_AudioEngCfgData;
    static std::vector<CharacterVOInfo> m_CharacterVOData;
    static std::vector<CharacterReactionAnims> m_CharacterReactAnims;
    static std::vector<AnnouncerShout> m_AnnouncerDatabase;
    static StickerInfo * GetStickerFromName(const char*);  // 0x006D9570
    static HUDSetup *m_HUDSetup;  // 0x00BD0370
    static unsigned int m_bMetalSonicAndOutrunDLCAvailable;  // 0x00BD0374
    static BonusXPInfo *m_pBonusXPInfo;  // 0x00BD0168
    static CharacterAnimationData *m_pCharacterAnimationData;  // 0x00BD0158
    static CharacterXPInfo *m_pCharacterXPInfo;  // 0x00BD0164
    static EventInfo *m_pEventData;  // 0x00BD0270
    static FruitMachineAwardInfo *m_pFruitMachineAwardsInfo;  // 0x00BD01E0
    static FruitMachineChallengeInfo *m_pFruitMachineChallengesInfo;  // 0x00BD01DC
    static GPInfo *m_pGPInfo[12];  // 0x00BD0218
    static GameCompleteInfo *m_pGameCompleteInfo;  // 0x00BD0160
    static PPEventInfo *m_pPPEventsInfo;  // 0x00BD01F0
    static PositionXPInfo *m_pPositionXPInfo;  // 0x00BD016C
    static RacerInfo *m_pRacerInfo;  // 0x00BD0268
    static RacerModsInfo *m_pRacerModsInfo;  // 0x00BD0170
    static RacerParams *m_pRacerParams;  // 0x00BD0264
    static StickerInfo *m_pStickerInfo;  // 0x00BD01D8
    static TrackInfo *m_pTrackData;  // 0x00BD026C
    static WTChapterInfo *m_pWTChapterInfo[8];  // 0x00BD01F8
    static WTEventInfo *m_pWTEventsInfo;  // 0x00BD01F4
    static unsigned int m_uNumCharacterXPs;  // 0x00BD0328
    static unsigned int m_uNumEvents;  // 0x00BD035C
    static unsigned int m_uNumFruitMachineAwards;  // 0x00BD0350
    static unsigned int m_uNumFruitMachineChallenges;  // 0x00BD0354
    static unsigned int m_uNumGames;  // 0x00BD0360
    static unsigned int m_uNumOPArenaEvents;  // 0x00BD0344
    static unsigned int m_uNumOPLuckyEvents;  // 0x00BD0348
    static unsigned int m_uNumOPLuckySingleRaceNonMirrored;  // 0x00BD034C
    static unsigned int m_uNumOPRaceEvents;  // 0x00BD033C
    static unsigned int m_uNumOPSingleRaceEventsNonMirrored;  // 0x00BD0340
    static unsigned int m_uNumPPEvents;  // 0x00BD0338
    static unsigned int m_uNumRacerMods;  // 0x00BD031C
    static unsigned int m_uNumRacers;  // 0x00BD0318
    static unsigned int m_uNumStickers;  // 0x00BD0320
    static unsigned int m_uNumTracks;  // 0x00BD0358
    static unsigned int m_uNumWTChapters;  // 0x00BD032C
    static unsigned int m_uNumWTEvents;  // 0x00BD0334
    static ExcelData m_AIProfileExcelData;  // 0x00BD03D0
    static ExcelData m_AnimParamsExcelData;  // 0x00BD0620
    static ResourceList m_AnimationDatabaseResources;  // 0x00BD06E8
    static ExcelData m_AnnouncerExcelData;  // 0x00BD0600
    static ExcelData m_AudioDatExcelData;  // 0x00BD05A0
    static int m_CurrentState;  // 0x00BD0274
    static ExcelData m_FruitMachineAwardsExcelData;  // 0x00BD0590
    static ExcelData m_GPExcelData[12];  // 0x00BD0420
    static ExcelData m_GameCompleteExcelData;  // 0x00BD0410
    static ResourceList m_GameDatabaseResources;  // 0x00BD06E0
    static void *m_GameModesSetupFile;  // 0x00BD02DC
    static unsigned int m_GameModesSetupFileSize;  // 0x00BD02E0
    static ExcelData m_GoldenAxeExcelData;  // 0x00BD05E0
    static void *m_HUDSetupFile;  // 0x00BD02F0
    static unsigned int m_HUDSetupFileSize;  // 0x00BD02F4
    static ExcelData m_ModesExcelData;  // 0x00BD05C0
    static ExcelData m_OPEventsExcelData;  // 0x00BD0580
    static ExcelData m_PPEventsExcelData;  // 0x00BD0570
    static ExcelData m_PodAllocationExcelData;  // 0x00BD0610
    static ExcelData m_PositionXPExcelData;  // 0x00BD0400
    static ExcelData m_PursuitExcelData;  // 0x00BD05D0
    static ExcelData m_RacerExcelData;  // 0x00BD03E0
    static ExcelData m_RacerModsExcelData;  // 0x00BD03F0
    static void *m_RacerSlowdownSetupFile;  // 0x00BD0308
    static unsigned int m_RacerSlowdownSetupFileSize;  // 0x00BD030C
    static ExcelData m_StickersExcelData;  // 0x00BD0630
    static ExcelData m_TrackExcelData;  // 0x00BD05B0
    static ExcelData m_TutorialExcelData;  // 0x00BD05F0
    static void *m_VehicleScalingSetupFile;  // 0x00BD0310
    static unsigned int m_VehicleScalingSetupFileSize;  // 0x00BD0314
    static ExcelData m_VersusExcelData;  // 0x00BD0640
    static ResourceList m_VersusGameModeResources;  // 0x00BD06E4
    static void *m_VersusGameModeSetupFile;  // 0x00BD02E4
    static ExcelData m_WTChapterExcelData[8];  // 0x00BD04E0
    static ExcelData m_WTEventsExcelData;  // 0x00BD0560
    static void *m_WeaponPodManagerSetupFile;  // 0x00BD0300
    static unsigned int m_WeaponPodManagerSetupFileSize;  // 0x00BD0304
    static void *m_WeaponPodSetupFile;  // 0x00BD02F8
    static unsigned int m_WeaponPodSetupFileSize;  // 0x00BD02FC
    static unsigned int m_bDLC3Available;  // 0x00BD0378
    static unsigned int m_bDLC4Available;  // 0x00BD037C
    static void *m_boostSetupFile;  // 0x00BD02E8
    static unsigned int m_boostSetupFileSize;  // 0x00BD02EC
    static unsigned int m_frontEndXMLFileSize;  // 0x00BD02D8
    static ::stFrontEndExposedGlobals *m_frontendSystemData;  // 0x00BD0364
    static void *m_pAIProfileDatFile;  // 0x00BD0278
    static void *m_pAnimParamsDataFile;  // 0x00BD02AC
    static void *m_pAnnouncerDatFile;  // 0x00BD0290
    static void *m_pAudioDatFile;  // 0x00BD028C
    static RacerCameraSetups *m_pCameraSetups;  // 0x00BD0388
    static void *m_pEffectXmlFile;  // 0x00BD02BC
    static void *m_pFrontendDataFile;  // 0x00BD02D4
    static void *m_pFruitMachineAwardsDatFile;  // 0x00BD0178
    static void *m_pGPDatFile[12];  // 0x00BD0188
    static void *m_pGameCompleteDatFile;  // 0x00BD0288
    static GameInfo *m_pGameData;  // 0x00BD0174
    static void *m_pGoldenAxeDatFile;  // 0x00BD02A0
    static void *m_pModesDatFile;  // 0x00BD0298
    static PPEventInfo *m_pOPArenaEventsInfo;  // 0x00BD01E8
    static void *m_pOPEventsDatFile;  // 0x00BD017C
    static PPEventInfo *m_pOPLuckyEventsInfo;  // 0x00BD01E4
    static PPEventInfo *m_pOPRaceEventsInfo;  // 0x00BD01EC
    static void *m_pPPEventsDatFile;  // 0x00BD0180
    static void *m_pPodAllocFile;  // 0x00BD02B0
    static void *m_pPositionXPDatFile;  // 0x00BD0284
    static void *m_pRacerDatFile;  // 0x00BD027C
    static void *m_pRacerModsDatFile;  // 0x00BD0280
    static void *m_pScoringSystemFile;  // 0x00BD02CC
    static void *m_pStickersDatFile;  // 0x00BD02B4
    static void *m_pTrackDatFile;  // 0x00BD0294
    static void *m_pTutorialDatFile;  // 0x00BD02B8
    static RacerVehicleSetups *m_pVehicleSetups;  // 0x00BD0384
    static VersusCharacterInfo *m_pVersusCharacters[6];  // 0x00BD024C
    static void *m_pWTChapterDatFile[8];  // 0x00BD01B8
    static void *m_pWTEventsDatFile;  // 0x00BD0184
    static void *m_pWeaponEffectXMLFile;  // 0x00BD02A8
    static void *m_pWeaponXMLFile;  // 0x00BD02A4
    static unsigned int m_scoringSystemFileSize;  // 0x00BD02D0
    static unsigned int m_uNumGPS;  // 0x00BD0330
    static unsigned int m_uNumPositionXPs;  // 0x00BD0324
    static unsigned int m_weaponEffectXMLFileSize;  // 0x00BD02C8
    static WeaponFx::WeaponFxDatabase *m_weaponFxDatabase;  // 0x00BD0380
    static unsigned int m_weaponXMLFileSize;  // 0x00BD02C4
    static ScoringSystemSetup *m_scoringSystemData;  // 0x00BD0368
    static void SetupGameModeData();  // Declares SetupGameModeData.
    static void SetupStickerData();  // 0x006D84D0
    static void SetupPositionXPData();  // 0x006D8560
    static void SetupGameCompleteData();  // 0x006D86E0
    static void SetupPPData();  // 0x006D8740
    static void SetupFruitMachineAwardsData();  // 0x006D87D0
    static void SetupOPData();  // 0x006D88E0
    static void SetupGPData();  // 0x006D8AB0
    static void SetupRacerModsData();  // 0x006D8BC0
    static void SetupEventData();  // 0x006D9050
    static void SetupVersusData();  // 0x006D90F0
    static TrackInfo * FindTrackByDirectoryName(const char*);  // 0x006D91E0
    static PositionXPInfo * GetPositionXPInfo(unsigned int);  // 0x006D9240 [callgraph2]
    static GameCompleteInfo * GetGameCompleteInfo();  // 0x006D9270 [file-fp]
    static BonusXPInfo * GetBonusXPInfo();  // 0x006D9280 [callgraph3]
    static CharacterXPInfo * GetCharacterXPInfoByIndex(unsigned int);  // 0x006D9290
    static RacerModsInfo * GetRacerModsInfo(unsigned int);  // 0x006D92A0 [callgraph2]
    static TrackInfo * GetTrackFromIndex(unsigned int);  // 0x006D92E0
    static unsigned int GetTrackIndex(const char*);  // 0x006D9300
    static unsigned int GetRacerIndex(const RacerInfo*);  // 0x006D9360
    static EventInfo * GetEvent(unsigned int);  // 0x006D9390
    static GameInfo * GetGame(unsigned int);  // 0x006D93D0
    static GameInfo * GetGameByIndex(unsigned int);  // 0x006D9410
    static TrackInfo * GetTrack(unsigned int);  // 0x006D9420 [callgraph3]
    static GPInfo * GetGP(unsigned int);  // 0x006D9460
    static RacerInfo * GetRacer(unsigned int);  // 0x006D9490
    static RacerInfo * GetRacerFromIndex(unsigned int);  // 0x006D94D0
    static RacerInfo * GetRacerFromNetworkID(int);  // 0x006D94F0 [callgraph2]
    static TrackInfo * GetTrackFromNetworkID(int);  // 0x006D9530
    // GetStickerFromName(const char*) static;  // 0x006D9570
    static StickerInfo * GetStickerFromOrderIndex(unsigned int);  // 0x006D95F0
    static void SetupScoringSystemData();  // 0x006DA7D0
    static void SetupFrontEndData();  // 0x006DA8C0
    static void SetupGameData();  // 0x006DA9A0
    static EventInfo * GetEvent(const SlStringT<char>&);  // 0x006DAA90
    static TrackInfo * GetTrack(const char*);  // 0x006DAAF0
    static WeaponAudioInfo * GetWeaponAudio(int);  // 0x006DAB50
    static RumbleInfo * GetRumbleInfo(int);  // 0x006DABA0
    static VehicleAudioInfo * GetVehicleAudio(unsigned int);  // 0x006DABF0 [callgraph2]
    static CharacterVOInfo * GetCharacterVO(unsigned int);  // 0x006DAC90
    static AllStarWeaponAudioInfo * GetAllStarWeaponAudio(unsigned int);  // 0x006DAD40 [callgraph3]
    static CharacterReactionAnims * GetCharacterReactAnims(unsigned int);  // 0x006DADE0
    static AudioEngCfgInfo * GetEngineConfig(unsigned int);  // 0x006DAE40 [callgraph2]
    static void SetupGameSpreadSheets();  // 0x006DCA60 [callers2]
    static void LoadAnimationSpreadsheets();  // 0x006DE1B0
    static void SetupWorldTourChapterData();  // 0x006DE3A0
    // SetupXMLData(void*, unsigned int, const char*, void (SlXMLAttribute*, unsigned int)*, void (void*)*) static;  // 0x006DE910
    static RacerInfo * FindRacerByDirectoryName(const char*);  // 0x006DEA70
    static RacerInfo * GetRacer(const char*);  // 0x006DEBB0 [callgraph2]
    static void SetupRacerData();  // 0x006DEC10
    static void SetupAudioEngCfgData();  // 0x006E18E0
    static void SetupVehicleAudioData();  // 0x006E19A0
    static void SetupWeaponAudioData();  // 0x006E1B20
    static void SetUpAllStarWeaponAudio();  // 0x006E1C90
    static void SetupRumbleData();  // 0x006E1E00
    static void SetupCharacterVoData();  // 0x006E1F70
    static void SetUpCharacterReactionAnims();  // 0x006E20E0
    static void SetupRacerGroups();  // 0x006E2260
    static void SetupTrackGroups();  // 0x006E2460
    static void SetUpAnnouncerDatabase();  // 0x006E2950
    static void SetupTrackData();  // 0x006E3340 [scored]
    static void SetupDatabases();  // 0x006E33F0
    static void LoadGameDatabases();  // 0x006E3ED0
    static bool UpdateLoading();  // 0x006E4E80
    static void CleanUp();  // 0x006E5C20
};

AllStarWeaponAudioInfo* GameDatabase_GetAllStarWeaponAudio(int index);  // 0x006DAD00
int GameDatabase_GetNumAllStarWeaponAudio();                              // 0x006DACE0

class Column;

class AllStarWeaponAudioInfo
{
public:
    void Populate(Column*);  // 0x006D6340

    unsigned int m_nameHash; // +0x0
    const char * m_displayName; // +0x4
    int m_allStarId; // +0x8
    const char * m_events[20]; // +0xC
    const char * m_soundBank; // +0x5C
};

class AudioEngCfgInfo
{
public:
    void Populate(Column*);  // 0x006DC5A0

    unsigned int m_nameHash; // +0x0
    ::iSEngAuSimConfig m_config; // +0x4
};

class BonusXPInfo
{
public:
    void Populate(Column*);  // 0x006D4E80

    int m_bonusXP[13]; // +0x0
};

// m_bonusXP's first per-class entry (Guessed: name)
const unsigned int kBonusXP_PerClass = 4;

class CharacterReactionAnims
{
public:
    void Populate(Column*);  // 0x006E13D0

    unsigned int m_nameHash; // +0x0
    int m_animHashes[27][10]; // +0x4
};

class CharacterVOInfo
{
public:
    void Populate(Column*);  // 0x006D64E0

    unsigned int m_nameHash; // +0x0
    const char * m_reactions[27]; // +0x4
    const char * m_soundBank; // +0x70
    const char * m_dialogueEvent; // +0x74
};

class EventInfo
{
public:
    void Populate(Column*);  // 0x006D51C0

    unsigned int m_nameHash; // +0x0
    const char * m_displayName; // +0x4
    unsigned int m_sumoToolRefHash; // +0x8
    unsigned int m_sumoToolImageHash; // +0xC
    unsigned int m_sumoToolNavImageHash; // +0x10
    unsigned int m_objectiveHash; // +0x14
    unsigned int m_targetHash; // +0x18
    unsigned int m_completionHash; // +0x1C
    unsigned int m_failHash; // +0x20
    const char * m_pName; // +0x24
    int m_maxRacers; // +0x28
    int m_maxHumans; // +0x2C
    int m_maxAIRacers; // +0x30
    unsigned int m_numRounds; // +0x34
    int m_round1; // +0x38
    int m_round2; // +0x3C
    int m_round3; // +0x40
    int m_round4; // +0x44
    int m_tracks[4]; // +0x48
    unsigned int m_mirrored[4]; // +0x58
    int m_humanRacer1; // +0x68
    int m_humanRacer2; // +0x6C
    int m_humanRacer3; // +0x70
    int m_humanRacer4; // +0x74
    int m_aiRacer1; // +0x78
    int m_aiRacer2; // +0x7C
    int m_aiRacer3; // +0x80
    int m_aiRacer4; // +0x84
    int m_aiRacer5; // +0x88
    int m_aiRacer6; // +0x8C
    int m_aiRacer7; // +0x90
    int m_aiRacer8; // +0x94
    int m_aiRacer9; // +0x98
    int m_aiRacer10; // +0x9C
    int m_aiRacer11; // +0xA0
    int m_aiRacer12; // +0xA4
    bool m_unlocked; // +0xA8
    bool m_unlockedDefault; // +0xA9
    bool m_played; // +0xAA
    bool m_playedDefault; // +0xAB
    bool m_new; // +0xAC
    bool m_newDefault; // +0xAD
    bool m_availableInFrontEnd; // +0xAE
    bool m_availableInFrontEndDefault; // +0xAF
    bool m_availableInCustomGame; // +0xB0
    bool m_availableInCustomGameDefault; // +0xB1
    bool m_wiiUOnly; // +0xB2
    bool m_wiiUOnlyDefault; // +0xB3
};

class PPEventInfo
{
public:
    void Populate(Column*);  // 0x006D5780

    unsigned int m_nameHash; // +0x0
    unsigned int m_eventType; // +0x4
    const char * m_modeSetupSheet; // +0x8
    unsigned int m_track; // +0xC
    int m_laps; // +0x10
    bool m_mirrored; // +0x14
    int m_rollingStart; // +0x18
    int m_maxAIOverride; // +0x1C
    int m_maxPlayersOverride; // +0x20
};

class FruitMachineAwardInfo
{
public:
    void Populate(Column*);  // 0x006D55A0

    const char * m_pName; // +0x0
    unsigned int m_nameHash; // +0x4
    int m_titleHash; // +0x8
    unsigned int m_valid; // +0xC
    int m_chance; // +0x10
    int m_restrictions; // +0x14
    const char * m_tracks; // +0x18
    int m_iconHash; // +0x1C
    int m_icon; // +0x20
    float m_value; // +0x24
};

class GameCompleteInfo
{
public:
    void Populate(Column*);  // 0x006D4F80

    float m_values[19]; // +0x0
};

class GPInfo
{
public:
    void Populate(Column*);  // 0x006D5A60
    void PopulateEvent(Column*, int);  // 0x006D5B50

    unsigned int m_nameHash; // +0x0
    const char * m_displayName; // +0x4
    bool m_unlocked; // +0x8
    bool m_unlockedDefault; // +0x9
    bool m_played; // +0xA
    bool m_playedDefault; // +0xB
    bool m_new; // +0xC
    bool m_newDefault; // +0xD
    int m_bestPositions[4]; // +0x10
    int m_bestPositionsDefault[4]; // +0x20
    float m_bestTime; // +0x30
    float m_bestTimeDefault; // +0x34
    const char * m_sumoToolRefString; // +0x38
    int m_sumoToolIconHash; // +0x3C
    int m_audio; // +0x40
    unsigned int m_numEvents; // +0x44
    GPEventInfo m_events[4]; // +0x48
};

class PlaneHandlingMultipliers
{
public:
    PlaneHandlingMultipliers()  // in line in PlaneHandlingMultipliersPair's constructor
    {
        m_speedMul = 1.0f;
        m_accelMul = 3.0f;
        m_gravityMul = 0;
        m_driftMul = 1.25f;
        m_yawMul = 1.1f;
        m_rollMul = 1.5f;
        m_pitchMul = 2.0f;
        m_rudderSpeedMul = 1.0f;
        m_elevatorSpeedMul = 1.0f;
        m_rudderPowerMul = 1.0f;
        m_elevatorPowerMul = 1.0f;
        m_rudderRestoreSpeedMul = 3.0f;
        m_elevatorRestoreSpeedMul = 3.0f;
        m_rollLimitDegsMul = 0.6f;
        m_driftRollLimitDegsMul = 0.6f;
    }
    void Serialise(SlXMLAttribute *parent, unsigned int flags, unsigned int normalPlane);  // 0x006D80E0

    float m_speedMul; // +0x0
    float m_accelMul; // +0x4
    float m_gravityMul; // +0x8
    float m_driftMul; // +0xC
    float m_rollMul; // +0x10
    float m_yawMul; // +0x14
    float m_pitchMul; // +0x18
    float m_rudderSpeedMul; // +0x1C
    float m_elevatorSpeedMul; // +0x20
    float m_rudderRestoreSpeedMul; // +0x24
    float m_elevatorRestoreSpeedMul; // +0x28
    float m_rudderPowerMul; // +0x2C
    float m_elevatorPowerMul; // +0x30
    float m_rollLimitDegsMul; // +0x34
    float m_driftRollLimitDegsMul; // +0x38
};

class PlaneHandlingMultipliersPair
{
public:
    PlaneHandlingMultipliersPair();  // 0x006DA430
    // PlaneHandlingMultipliersPair();  // 0x006DA430

    PlaneHandlingMultipliers m_hoverPlane; // +0x0
    PlaneHandlingMultipliers m_normalPlane; // +0x3C
};

class RacerBoatStatCurves
{
public:
    RacerBoatStatCurves();  // 0x006D7520
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D7870
    ~RacerBoatStatCurves();  // 0x006D8F00
    // RacerBoatStatCurves();  // 0x006D7520
    // ~RacerBoatStatCurves();  // 0x006D8F00

    SlCoreDataCurve m_speedMul; // +0x0
    SlCoreDataCurve m_dragPowerMul; // +0x28
    SlCoreDataCurve m_slowdown; // +0x50
    SlCoreDataCurve m_turnAngleMul; // +0x78
    SlCoreDataCurve m_steerSpeedMul; // +0xA0
    SlCoreDataCurve m_yawAngAccelRateMul; // +0xC8
    SlCoreDataCurve m_yawMaxAngVelMul; // +0xF0
    SlCoreDataCurve m_downForceMul; // +0x118
    SlCoreDataCurve m_driftMul; // +0x140
    SlCoreDataCurve m_enterTimeMul; // +0x168
    SlCoreDataCurve m_stickSpeedMul; // +0x190
    SlCoreDataCurve m_boostMul; // +0x1B8
};

class RacerCameraDelta
{
public:
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D66E0

    float m_baseElevationDelta; // +0x0
    float m_distanceOffsetDelta; // +0x4
    float m_targetYDelta; // +0x8
    float m_velocityBlendDelta; // +0xC
    float m_accelDistDelta; // +0x10
    float m_accelSpeedMul; // +0x14
    float m_rollMul; // +0x18
};

class RacerCameraSetup
{
public:
    RacerCameraSetup()  // in line in RacerCameraSetups' constructor
    {
        m_baseElevation = 0.35f;
        m_distanceOffset = -12.0f;
        m_targetY = 1.2f;
        m_fovDegs = 55.0f;
        m_rollMul = 0.0f;
        m_velocityBlend = 0.7f;
        m_speedShakeMul = 1.25f;
        m_boostMul = 0.65f;
    }
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D6840

    float m_baseElevation; // +0x0
    float m_distanceOffset; // +0x4
    float m_targetY; // +0x8
    float m_fovDegs; // +0xC
    float m_rollMul; // +0x10
    float m_velocityBlend; // +0x14
    float m_speedShakeMul; // +0x18
    float m_boostMul; // +0x1C
};

class RacerCameraSetups
{
public:
    RacerCameraSetups();  // 0x006DE680

    SlCameraChaseParams m_carChase; // +0x0
    GameCameraChaseDef m_carChaseDef; // +0x310
    SlCameraChaseParams m_boatChase; // +0x410
    GameCameraChaseDef m_boatChaseDef; // +0x720
    SlCameraChaseParams m_planeChase; // +0x820
    GameCameraChaseDef m_planeChaseDef; // +0xB30
    SlCameraChaseParams m_weaponChase; // +0xC30
    GameCameraChaseDef m_weaponChaseDef; // +0xF40
    SlCameraTrackSideDef m_trackside; // +0x1040
    RacerCameraSetup m_carArena; // +0x1130
    RacerCameraSetup m_boatArena; // +0x1150
    RacerCameraSetup m_planeArena; // +0x1170
    RacerCameraZoomDelta m_allStarZoom; // +0x1190
};

class RacerCarStatCurves
{
public:
    RacerCarStatCurves();  // 0x006D6EE0
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D7260
    ~RacerCarStatCurves();  // 0x006D8DF0
    // RacerCarStatCurves();  // 0x006D6EE0
    // ~RacerCarStatCurves();  // 0x006D8DF0

    SlCoreDataCurve m_speedMul; // +0x0
    SlCoreDataCurve m_fwdFrictionMul; // +0x28
    SlCoreDataCurve m_torqueMul; // +0x50
    SlCoreDataCurve m_aerodynamicAccelMul; // +0x78
    SlCoreDataCurve m_slowdown; // +0xA0
    SlCoreDataCurve m_sideFrictionMul; // +0xC8
    SlCoreDataCurve m_aftertouchMul; // +0xF0
    SlCoreDataCurve m_restoreSpeed; // +0x118
    SlCoreDataCurve m_steerSpeed; // +0x140
    SlCoreDataCurve m_driftMul; // +0x168
    SlCoreDataCurve m_enterTimeMul; // +0x190
    SlCoreDataCurve m_stickSpeedMul; // +0x1B8
    SlCoreDataCurve m_boostMul; // +0x1E0
};

class RacerModsInfo
{
public:
    void Populate(Column*);  // 0x006D5130

    unsigned int m_nameHash; // +0x0
    int m_displayHash; // +0x4
    int m_speed; // +0x8
    int m_acceleration; // +0xC
    int m_handling; // +0x10
    int m_boost; // +0x14
    int m_allStar; // +0x18
    int m_textureHash; // +0x1C
};

class RacerPlaneStatCurves
{
public:
    RacerPlaneStatCurves();  // 0x006D7B00
    void Serialise(SlXMLAttribute *parent, unsigned int flags);  // 0x006D7E50
    // RacerPlaneStatCurves();  // 0x006D7B00

    SlCoreDataCurve m_speedMul; // +0x0
    SlCoreDataCurve m_thrustMul; // +0x28
    SlCoreDataCurve m_gravityMul; // +0x50
    SlCoreDataCurve m_slowdown; // +0x78
    SlCoreDataCurve m_rudderSpeedMul; // +0xA0
    SlCoreDataCurve m_elevatorSpeedMul; // +0xC8
    SlCoreDataCurve m_yawRateMul; // +0xF0
    SlCoreDataCurve m_pitchRateMul; // +0x118
    SlCoreDataCurve m_driftMul; // +0x140
    SlCoreDataCurve m_enterTimeMul; // +0x168
    SlCoreDataCurve m_stickSpeedMul; // +0x190
    SlCoreDataCurve m_boostMul; // +0x1B8
};

class RacerVehicleSetups
{
public:
    RacerVehicleSetups();  // 0x006DE830

    CarSetup m_carSetup; // +0x0
    BoatSetup m_boatSetup; // +0x740
    SlAeroplaneSetup m_planeSetup; // +0xB70
    RacerHoverSetup m_hoverSetup; // +0xD60
    PlaneHandlingMultipliersPair m_planeMultipliers; // +0x1068
    RacerCarStatCurves m_carRacingCurves; // +0x10E0
    RacerCarStatCurves m_carArenaCurves; // +0x12E8
    RacerBoatStatCurves m_boatRacingCurves; // +0x14F0
    RacerBoatStatCurves m_boatArenaCurves; // +0x16D0
    RacerPlaneStatCurves m_planeRacingCurves; // +0x18B0
    RacerPlaneStatCurves m_planeArenaCurves; // +0x1A90
};

class RacerSetupOverrides
{
public:
    RacerSetupOverrides();  // 0x006D8C50

    RacerVehicleSetups * m_pVehicleSetups; // +0x0
    RacerCameraSetups * m_pCameraSetups; // +0x4
    RacerCarPhysicsOverride m_car; // +0x10
    RacerBoatPhysicsOverride m_boat; // +0x60
    RacerPlanePhysicsOverride m_plane; // +0x90
    RacerPlanePhysicsOverride m_allStarPlane; // +0xE0
    RacerCameraDelta m_carCameraDelta; // +0x130
    RacerCameraDelta m_boatCameraDelta; // +0x14C
    RacerCameraDelta m_planeCameraDelta; // +0x168
    RacerCameraDelta m_allStarCameraDelta; // +0x184
    unsigned int m_weightClass; // +0x1A0
};

class RumbleInfo
{
public:
    void Populate(Column*);  // 0x006D63C0

    int m_id; // +0x0
    const char * m_events[21]; // +0x4
};

class StickerInfo
{
public:
    void Populate(Column*);  // 0x006D4D10

    unsigned int m_nameHash; // +0x0
    int m_order; // +0x4
    unsigned int m_achievement; // +0x8
    unsigned int m_descHash; // +0xC
    unsigned int m_awardDescHash; // +0x10
    int m_threshold; // +0x14
    int m_resetThresh; // +0x18
    unsigned int m_awardInGame; // +0x1C
    int m_criteria; // +0x20
    unsigned int m_include; // +0x24
    unsigned int m_repeatable; // +0x28
    unsigned int m_useCriteria; // +0x2C
    unsigned int m_showProgression; // +0x30
    const char * m_pName; // +0x34
};

class TrackInfo
{
public:
    // the music kinds (m_musicKind, the "MusicType" column); Guessed: the names, from the behaviour
    enum MusicType
    {
        kMusicType_BasicLoop,
        kMusicType_DriveMode,
        kMusicType_PerLap
    };

    void PopulateMusicValues(Column*);  // 0x006E2660
    void Populate(Column*);  // 0x006E2B50

    unsigned int m_nameHash; // +0x0
    const char * m_pDisplayName; // +0x4
    int m_networkId; // +0x8
    const char * m_pTrackDirectory; // +0xC
    const char * m_pTrackEntity; // +0x10
    const char * m_pSoundBank; // +0x14
    const char * m_pMusic; // +0x18
    const char * m_pMusicStop; // +0x1C
    const char * m_pAmbienceEvent; // +0x20
    const char * m_pAmbience; // +0x24
    const char * m_pLiquid; // +0x28
    const char * m_pStartVehicle; // +0x2C
    const char * m_pTimeAttackStartVehicle; // +0x30
    int m_arena; // +0x34
    bool m_availableInFrontEnd; // +0x38
    bool m_availableInFrontEndDefault; // +0x39
    bool m_unlocked; // +0x3A
    bool m_unlockedDefault; // +0x3B
    bool m_played; // +0x3C
    bool m_playedDefault; // +0x3D
    bool m_new; // +0x3E
    bool m_newDefault; // +0x3F
    bool m_mirrorUnlocked; // +0x40
    bool m_mirrorUnlockedDefault; // +0x41
    bool m_mirrorPlayed; // +0x42
    bool m_mirrorPlayedDefault; // +0x43
    bool m_mirrorNew; // +0x44
    bool m_mirrorNewDefault; // +0x45
    const char * m_pSumoToolRefString; // +0x48
    const char * m_pWT2DIslandString; // +0x4C
    int m_announcerNameHash; // +0x50
    int m_announcerNameMirrorHash; // +0x54
    float m_additionalCameraRoll; // +0x58
    float m_autoStartGridOffset; // +0x5C
    float m_outOfBoundsOffset; // +0x60
    const char * m_pTrackIntroIP; // +0x64
    int m_trackIntroLogo; // +0x68
    int m_trackImageHash; // +0x6C
    int m_dLCTrackImageMirrorHash; // +0x70
    int m_trackLobbyImageHash; // +0x74
    int m_wTEventSelectLogoHash; // +0x78
    int m_trackLogoImageHash; // +0x7C
    int m_staffGhostLevel; // +0x80
    int m_staffGhostLevelDefault; // +0x84
    int m_staffGhostLevelMirrored; // +0x88
    int m_staffGhostLevelMirroredDefault; // +0x8C
    const char * m_pLoadingScreen; // +0x90
    unsigned int m_fruitBackground; // +0x94
    int m_loadingScreenScene; // +0x98
    int m_partyPlayModeImageHash; // +0x9C
    const char * m_pIslandModel; // +0xA0
    const char * m_pIslandCamera; // +0xA4
    const char * m_pIslandAudio[3]; // +0xA8
    bool m_staffGhostsBeaten; // +0xB4
    bool m_staffGhostsBeatenDefault; // +0xB5
    bool m_staffGhostsBeatenMirrored; // +0xB6
    bool m_staffGhostsBeatenMirroredDefault; // +0xB7
    float m_staffGhostTimes[4]; // +0xB8
    int m_staffChars[4]; // +0xC8
    float m_staffGhostTimesMirrored[4]; // +0xD8
    int m_staffCharsMirrored[4]; // +0xE8
    int m_defaultClassCProfile; // +0xF8
    int m_defaultClassBProfile; // +0xFC
    int m_defaultClassAProfile; // +0x100
    int m_defaultClassASProfile; // +0x104
    int m_defaultMirrorClassCProfile; // +0x108
    int m_defaultMirrorClassBProfile; // +0x10C
    int m_defaultMirrorClassAProfile; // +0x110
    int m_defaultMirrorClassASProfile; // +0x114
    int m_allowRollingStart; // +0x118
    int m_musicKind; // +0x11C
    int m_numLapStates; // +0x120
    int m_lapStates[10]; // +0x124
    int m_useViewportRenderSinglePlayer; // +0x14C
    float m_trackJumpTestLimit; // +0x150
    unsigned int m_defaultTrack : 1; unsigned int m_preOrderTrack : 1; unsigned int m_e3DemoTrack : 1; unsigned int m_dlcPack : 3; unsigned int m_invertHorizon : 1; // +0x154
    float m_miniMapZoom; // +0x158
    float m_miniMapRoll; // +0x15C
    float m_miniMapTilt; // +0x160
};

class VersusCharacterInfo
{
public:
    void Populate(Column*, unsigned int);  // 0x006D5660

    int m_rivals[20]; // +0x0
    char m_sheetName[64]; // +0x50
    int m_numberRounds; // +0x90
};

class WeaponAudioInfo
{
public:
    void Populate(Column*);  // 0x006D62E0

    int m_type; // +0x0
    const char * m_events[20]; // +0x4
};

class WTChapterInfo
{
public:
    void Populate(Column*);  // 0x006D5C00
    void PopulateNode(Column*, int, WTEventInfo*);  // 0x006D5D80
    void PopulateLinks(Column*, unsigned int);  // 0x006D61C0
    void PopulateGrid(Column*, unsigned int);  // 0x006DC480

    unsigned int m_nameHash; // +0x0
    const char * m_displayName; // +0x4
    const char * m_sumoToolRefString; // +0x8
    int m_backgroundHash; // +0xC
    int m_sumoToolIconHash; // +0x10
    bool m_unlocked; // +0x14
    bool m_unlockedDefault; // +0x15
    bool m_played; // +0x16
    bool m_playedDefault; // +0x17
    bool m_new; // +0x18
    bool m_newDefault; // +0x19
    unsigned int m_numNodes; // +0x1C
    int m_numEvents; // +0x20
    WTBaseNodeInfo m_nodes[24]; // +0x24
    const char * m_sceneFileName; // +0x11C4
    const char * m_cameraNode; // +0x11C8
    const char * m_cameraEntityNode; // +0x11CC
    const char * m_cameraAnimatorNode; // +0x11D0
    const char * m_cameraAnimation; // +0x11D4
    const char * m_trophyTransformNode; // +0x11D8
    int m_audio; // +0x11DC
    int m_warpGateLockedImageHash; // +0x11E0
    int m_warpGateImageHash; // +0x11E4
};

class FruitMachineChallengeInfo
{
public:
    void Populate(Column*);  // 0x006D56F0

    const char * m_pName; // +0x0
    unsigned int m_nameHash; // +0x4
    unsigned int m_valid; // +0x8
    unsigned int m_levels[4]; // +0xC
    int m_iconHash; // +0x1C
};
int IsValidXmlName(const char* name);

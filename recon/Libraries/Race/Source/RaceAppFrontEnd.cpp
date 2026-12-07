#include "WTEventInfo.h"
#include "Libraries/Race/Source/RaceAppFrontEnd.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"

#include "SuMTRand.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "SeCore/Common/SeApp.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameConfig.h"
#include "SlCore/Common/SlStringT.h"
#include "GameDatabase.h"

#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include <stdio.h>
#include <string.h>
#include "FrontEndManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/GameManager.h"
#include "PartyManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ResourceManager.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"
#include "SeRender/Common/SeWindow.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "AIProfileTypes.h"
#include "Libraries/Race/Source/AIProfile.h"
#include "SlFile/Common/SlFile.h"
#include <stdlib.h>
#include "NetBoardsUserData.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SumoPlatformPlatform.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "SoftResetManager.h"
#include "RaceNetworkManager.h"
#include "RaceNetReplay.h"
#include "Libraries/SumoNet/SumoNet/NetMatchOptionsState.h"

#include "Libraries/Race/Source/ModelViewerFrontEnd.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/Frontend/cTimeAttackSelect.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformSupport.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;
namespace SumoNet { class NetOnlineId; }

unsigned int g_RaceApp_SelectingPad;                                         // 0x00BC6C7C  pad that pressed select (0 for touch)
int m_uSelectedGameProfile;                                                 // 0x00BC6CC8
::cASNProfile* g_RaceApp_TestProfile;            // 0x00BC6D24
// g_RaceApp_TestSaveLoadStep: the Test Save/Load row's steps, one a frame. Guessed: the names.
enum
{
	kTestSaveLoad_StartLoad = 0,
	kTestSaveLoad_WaitLoad = 1,
	kTestSaveLoad_StartSave = 2,
	kTestSaveLoad_WaitSave = 3,
	kTestSaveLoad_Done = 4
};
bool g_RaceApp_TestSaveLoadStarted;                                          // 0x00BC6CE8
int g_RaceApp_TrackIndex;                                                    // 0x00BC6CA8
int m_uSpecificPlayer;                                                // 0x00BC6CD0
int g_RaceApp_SavedTrackIndex;                                               // 0x00BC6D20
int g_RaceApp_Cars[10];                          // 0x00BC6C80
int g_RaceApp_SavedCars[10];                     // 0x00BC6CF8
int g_RaceApp_NumRacers = 1;                                          // 0x00B61D58
int g_RaceApp_PrivateView = -1;                                              // 0x00B61D5C
int g_RaceApp_PlayerRacer = -1;                                       // 0x00B61D60
int g_RaceApp_NumLaps = -1;                                                  // 0x00B61D64
int g_RaceApp_NumAI = -1;                                                    // 0x00B61D68
int g_RaceApp_MenuMode = eFrontEndMode_SingleRace;                                           // 0x00B61D6C
int g_RaceApp_Difficulty = 1;                                         // 0x00B61D70
int g_RaceApp_UseLan = 1;                                                    // 0x00B61D74
int g_RaceApp_WorldTourEvent = -1;                                    // 0x00B61D78  -1: none

// one row of a debug menu: its position (rows 16 units apart), its id (the update's switch value),
// the texts and the setting it shows (none for a plain action)
struct RaceAppMenuItem
{
	float m_x;                                                  // +0x0
	float m_y;                                                  // +0x4
	int m_id;                                                   // +0x8
	const char* m_pPrefix;                                      // +0xC  empty in every row seen
	const char* m_pLabel;                                       // +0x10
	int* m_pValue;                                              // +0x14
};

namespace
{
	const double kMenuRowHeight = 16.0;

	const unsigned int kMenuChannel = 10;

	// the front end's states (OnUpdate); the menu row ids (kRow_) are the same numbers; guessed names
	enum State
	{
		kState_Idle = 0,
		kState_WaitDatabase = 1,
		kState_StartGameCountdown = 2,
		kState_WaitPreLoad = 4,
		kState_WaitResidentData = 5,
		kState_MainMenu = 7,
		kState_RaceSetup = 8,
		kState_GameMode = 9,
		kState_StartGame = 10,
		kState_SelectCar = 11,
		kState_SelectTrack = 12,
		kState_AnimViewer = 18,
		kState_FrontEnd = 19,
		kState_NoDemo = 20,
		kState_Demo = 21,
		kState_AssetViewer = 22,
		kState_RaceStart = 29,
		kState_NetRaceStart = 30,
		kState_SelectReplay = 31,
		kState_TestSaveLoad = 32,
		kState_ReplayStart = 33,
		kState_SelectGameProfile = 37,
		kState_CreateNetwork = 39,
		kState_JoinNetwork = 40,
		kState_SearchNetwork = 41,
		kState_NetLobby = 42,
		kState_Leaderboards = 45,
		kState_NetSelectTrack = 46,
		kState_NetSelectCar = 47,
		kState_SelectSpecificPlayer = 63,
		kState_Cheats = 68,
		kState_NoLists = 75
	};

	enum TestBoardState
	{
		kTestBoard_Start,
		kTestBoard_WaitNetwork,
		kTestBoard_Open,
		kTestBoard_Leave,
		kTestBoard_Idle,
		kTestBoard_Reading,
		kTestBoard_ReadingAttachment,
		kTestBoard_Writing,
		kTestBoard_WritingAttachment,
		kTestBoard_Failed,
	};

	const int kNumFilters = 3;
	const int kTestBoards = 1;              // the race boards

	enum
	{
		kMenuSelect = 1,
		kMenuBack = 2,
		kMenuOption = 3,
	};

	enum
	{
		kRow_Race = 0x08,
		kRow_GameMode = 0x09,
		kRow_StartGame = 0x0A,
		kRow_SelectCar = 0x0B,
		kRow_Track = 0x0C,
		kRow_Mirror = 0x0D,
		kRow_SplitScreenTracks = 0x0E,
		kRow_SplitScreenFps = 0x0F,
		kRow_PrivateView = 0x10,
		kRow_Players = 0x11,
		kRow_AnimViewer = 0x12,
		kRow_FrontEnd = 0x13,
		kRow_NoDemo = 0x14,
		kRow_Demo = 0x15,
		kRow_AssetViewer = 0x16,
		kRow_MenuMode = 0x17,
		kRow_RaceStart = 0x1D,
		kRow_NetRaceStart = 0x1E,
		kRow_PlayReplay = 0x1F,
		kRow_SaveLoad = 0x20,
		kRow_ReplayStart = 0x21,
		kRow_NumLaps = 0x22,
		kRow_NumAI = 0x23,
		kRow_AllAI = 0x24,
		kRow_Profile = 0x25,
		kRow_Lan = 0x26,
		kRow_CreateNetwork = 0x27,
		kRow_JoinNetwork = 0x28,
		kRow_SendInvite = 0x2B,
		kRow_ReadInvites = 0x2C,
		kRow_Leaderboards = 0x2D,
		kRow_Character = 0x3F,
		kRow_CarClass = 0x41,
		kRow_Difficulty = 0x42,
		kRow_WorldTourEvent = 0x43,
		kRow_QAHelpers = 0x44,
		kRow_RaceEndsImmediately = 0x45,
		kRow_RaceEndsAfterOneLap = 0x46,
		kRow_FinishingPosition = 0x47,
		kRow_WTPass = 0x48,
		kRow_TestAllStarPower = 0x49,
	};

	// the game types (g_RaceApp_GameType, the g_RaceApp_GameTypes row), named from the rows' name strings
	enum
	{
		kGameType_FreeDriveNoAI,
		kGameType_SingleRace,
		kGameType_BattleArena,
		kGameType_BattleRace,
		kGameType_CaptureTheChao,
		kGameType_Swag,
		kGameType_CrazyConga,
		kGameType_TargetSmash,
		kGameType_BoostChallenge,
		kGameType_HotLap,
		kGameType_HotLapWT,
		kGameType_Pursuit,
		kGameType_DriftChallenge,
		kGameType_Overtake,
		kGameType_GoldenAxe,
		kGameType_SkiesOfArcadia,
		kGameType_Knockout,
		kGameType_Versus,
		kGameType_GP1,
		kGameType_GP2,
		kGameType_GP3,
		kGameType_GP4,
		kGameType_GP5,
		kGameType_RingRace,
		kGameType_JetSetTag,
		kGameType_Shinobi,
		kGameType_BillyHatcher,
		kGameType_AllStarsMechanic,
		kGameType_WiiUPursuit,
		kGameType_BoostRace,
		kNumGameTypes
	};

	// the online menu's states
	enum
	{
		kNet_Start = 0,       // what the menu state asks: create (0x27) or search / quick join (0x28 / 0x29)
		kNet_Options = 1,     // the created game's options (game type, track, players, private, CPUs)
		kNet_Creating = 2,
		kNet_Searching = 3,
		kNet_PickMatch = 4,
		kNet_Joining = 5,
		kNet_Lobby = 6,
		kNet_InGame = 7,
		kNet_Voting = 8,
		kNet_Vote = 9,
		kNet_Error = 10
	};

	// the created game's option rows (kNet_Options; Guessed: the names)
	enum
	{
		kNetOption_GameType = 0,
		kNetOption_Track = 1,
		kNetOption_Players = 2,
		kNetOption_Private = 3,
		kNetOption_Cpus = 4,
		kNumNetOptions = 5
	};
}

struct RaceAppGameType
{
	const char* m_name;
	int m_eventId;
	char m_flag;
	char m_pad[3];
	const char* m_track;
};

// the difficulties' names in config.txt (DIFFICULTY=), in the difficulty order
const char* g_RaceApp_DemoDifficultyNames[4] = { "Easy (Class C)", "Medium (Class B)", "Hard (Class A)",
												"VeryHard (Class AllStar)" };  // 0x00B61D94

// a playtest demo's world tour event: its number and name
struct RaceAppPlaytestEvent
{
	int m_event;
	const char* m_pName;
};

RaceAppPlaytestEvent g_RaceApp_PlaytestEvents[2] = {
	{ 31, "Ring Race" },
	{ 37, "Boost Challenge" }
};                      // 0x00B61DA4  Ring Race, Boost Challenge

extern RaceAppMenuItem g_RaceApp_Events[29];
RaceAppMenuItem* g_RaceApp_EventTable = g_RaceApp_Events;                   // 0x00B61DB4 the main menu shown
int g_RaceApp_EventCount = 29;                                        // 0x00B61DB8
int g_RaceApp_DemoEventCount = 6;                                     // 0x00B61DBC

RaceAppGameType g_RaceApp_GameTypes[kNumGameTypes] = {
	{ "FreeDriveNoAI", 37945742, 0, "", "" },
	{ "SingleRace", 1426653127, 0, "", "" },
	{ "BattleArena", 1148482492, 1, "", "arena_jetsetradio_ld" },
	{ "BattleRace", -431268392, 0, "", "" },
	{ "CaptureTheChao", -860613260, 1, "", "arena_starlightcarnival_ld" },
	{ "Swag", 1960876052, 1, "", "" },
	{ "CrazyConga", -1160072871, 1, "", "arena_starlightcarnival_ld" },
	{ "TargetSmash", -1048956908, 0, "", "" },
	{ "BoostChallenge", 1018857908, 0, "", "" },
	{ "HotLap", 2044800348, 0, "", "" },
	{ "HotLapWT", 2011781852, 0, "", "" },
	{ "Pursuit", -1132717617, 0, "", "" },
	{ "DriftChallenge", -1334869621, 0, "", "" },
	{ "Overtake", -1614825061, 0, "", "panzerdragoon" },
	{ "GoldenAxe", -938917388, 0, "", "panzerdragoon" },
	{ "SkiesOfArcadia", -188996948, 1, "", "arena_skiesofarcadia_ld" },
	{ "Knockout", -2085497861, 0, "", "" },
	{ "Versus", -329748382, 0, "", "" },
	{ "GP1", 153037300, 0, "", "" },
	{ "GP2", 153037300, 0, "", "" },
	{ "GP3", 153037300, 0, "", "" },
	{ "GP4", 153037300, 0, "", "" },
	{ "GP5", 153037300, 0, "", "" },
	{ "RingRace", -1387033203, 0, "", "skysanctuary" },
	{ "JetSetTag", -911381210, 1, "", "arena_jetsetradio_ld" },
	{ "Shinobi", -1593168521, 1, "", "arena_shinobi_ld" },
	{ "BillyHatcher", 1813534482, 1, "", "arena_monkeyball_ld" },
	{ "AllStarsMechanic", 814756442, 0, "", "panzerdragoon" },
	{ "WiiUPursuit", -417652177, 0, "", "panzerdragoon" },
	{ "BoostRace", 1644125506, 0, "", "" }
};                             // 0x00B61DC0

int g_RaceApp_SavedNumRacers = -1;                                    // 0x00B61FA0  -1 = nothing saved
int g_RaceApp_SavedPrivateView = -1;                                         // 0x00B61FA4
unsigned int g_RaceApp_TestSaveLoadStep = 0xFFFFFFFFu;         // 0x00B61FA8
// 0x00B61FB0: the attachment the test writes (a dictionary entry)
char g_RaceApp_TestAttachment[0x17C] =
"attachment noun 1 a an act or means of fastening; b the state of being fastened.2 liking or affection \225 His attachment for the car was obsessive. 3 an extra partthat can be fitted to a machine, often used for changing its function slightly\225 a diffuser attachment for the hairdryer. 4 a legal seizure of a person or property.5 a temporary period of working with a different group.";
SlQuickRand32 g_RaceApp_TestRandom;                                       // 0x00B62148  the leaderboard test's random scores
unsigned char g_RaceApp_GameTypeFlag;                                        // 0x00BC6CD4
int g_RaceApp_GameType;                                                      // 0x00BC6CCC

int g_RaceApp_Mirrored;                                                      // 0x00BC6CAC
int g_RaceApp_DemoDifficulty;                                            // 0x00BC6CC4
int g_RaceApp_MenuStep;                                                      // 0x00BC6CBC
int g_RaceApp_SplitScreenFpsTest;                                            // 0x00BC6CB0
int g_RaceApp_SplitScreenTracks;                                             // 0x00BC6CB4
int g_RaceApp_AllAI;                                                         // 0x00BC6CC0
int g_RaceApp_DemoMenuLine;                                                  // 0x00BC6CEC
int g_RaceApp_EventMenuLine;                                                 // 0x00BC6CF0
int g_RaceApp_QuickMenuLine;                                                 // 0x00BC6CF4

namespace
{
	// the height of the row the counter stands on; the counter then moves on (2 leaves a gap). The
	// original reads the counter before it adds and multiplies the value it read: an inline's local
	// kept: the menu tables' initialisers advance the counter by 0, 1 or 2 per row (no ++ form for 0 and 2)
	float NextMenuRow(int& line, int advance)
	{
		const float y = static_cast<float>(line * kMenuRowHeight);
		line += advance;
		return y;
	}
}

RaceAppMenuItem g_RaceApp_DemoEvents[6] =            // descriptive name
{
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 1), kRow_StartGame, "", "Start Game", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 2), kRow_WorldTourEvent, "", "Select Event", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 1), kRow_Track, "", "Select Track", &g_RaceApp_TrackIndex },
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 1), kRow_SelectCar, "", "Select Character", &g_RaceApp_Cars[0] },
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 1), kRow_CarClass, "", "Select Class", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_DemoMenuLine, 0), kRow_Profile, "SetGameProfile", "Select AI Profile", &m_uSelectedGameProfile },
};    // 0x00B62150

RaceAppMenuItem g_RaceApp_Events[29] =            // descriptive name
{
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Race, "FreeDriveNoAI", "Free Drive", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Race, "SingleRace", "Single Race (Full Intro)", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_NoDemo, "", "FrontEnd (HD)", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_AssetViewer, "", "FrontEnd Asset Viewer", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_StartGame, "", "Start Game", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_GameMode, "", "Select Game Mode", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_WorldTourEvent, "", "Select WT Event", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Players, "", "Select Players", &g_RaceApp_NumRacers },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Character, "", "Select Character", &g_RaceApp_Cars[0] },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Track, "", "Select Track", &g_RaceApp_TrackIndex },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Mirror, "", "Mirror Tracks", &g_RaceApp_Mirrored },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_SplitScreenTracks, "", "Use SS Tracks", &g_RaceApp_SplitScreenTracks },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_SplitScreenFps, "", "SS FPS Test", &g_RaceApp_SplitScreenFpsTest },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_CarClass, "", "Select Car Class", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Difficulty, "", "Select Difficulty", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_Profile, "SetGameProfile", "Select AI Profile", &m_uSelectedGameProfile },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_PrivateView, "", "Select Private View", &g_RaceApp_PrivateView },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_SaveLoad, "", "Test Save/Load", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_Lan, "ToggleLan", "Use Lan/Wan", &g_RaceApp_UseLan },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_CreateNetwork, "NetworkRace", "Create Network Game", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_JoinNetwork, "MooMoo", "Join Network Game", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_SendInvite, "SendInvite", "Send Invitation", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_ReadInvites, "ReadInvites", "Read Invitations", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 2), kRow_Leaderboards, "Leaderboards", "Leaderboards...", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_MenuMode, "", "Pseudo Frontend Mode:", &g_RaceApp_MenuMode },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_PlayReplay, "", "Play Replay", &g_RaceApp_MenuStep },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_AnimViewer, "ApprovalsViewer", "Anin Viewer", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 1), kRow_QAHelpers, "", "QA Helpers", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_EventMenuLine, 0), kRow_Race, "SingleRaceNoIntro", "Single Race (Skip Intro)", 0 },
};    // 0x00B621E0

RaceAppMenuItem g_RaceApp_QuickMenu[7] =            // descriptive name
{
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 1), kRow_Race, "FreeDriveNoAI", "Free Drive", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 1), kRow_Race, "SingleRaceNoIntro", "Single Race (Skip Intro)", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 2), kRow_Race, "SingleRace", "Single Race (Full Intro)", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 1), kRow_GameMode, "", "Select Game Mode", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 2), kRow_StartGame, "", "Start Game", 0 },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 1), kRow_Players, "", "Select Players", &g_RaceApp_NumRacers },
	{ 0.0f, NextMenuRow(g_RaceApp_QuickMenuLine, 0), kRow_Character, "", "Select Character", g_RaceApp_Cars },
};    // 0x00B62498

RaceAppMenuItem g_RaceApp_RaceSetupMenu[4] =            // descriptive name
{
	{ 0.0f, static_cast<float>(kMenuRowHeight * 0), kRow_RaceStart, "", "Start Game" },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 2), kRow_NumLaps, "", "Num Laps", &g_RaceApp_NumLaps },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 3), kRow_NumAI, "", "Num AI  ", &g_RaceApp_NumAI },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 4), kRow_AllAI, "", "All AI  ", &g_RaceApp_AllAI },
};    // 0x00B62540

// the cheats menu (rows kRow_RaceEndsImmediately .. kRow_TestAllStarPower)
RaceAppMenuItem g_RaceApp_CheatMenu[5] =                                        // descriptive name
{
	{ 0.0f, static_cast<float>(kMenuRowHeight * 0), kRow_RaceEndsImmediately, "", "Race Ends Immediately", &g_GameConfig.m_forceRaceComplete },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 1), kRow_RaceEndsAfterOneLap, "", "Race Ends After 1 Lap", &g_GameConfig.m_debugOneLapRace },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 2), kRow_FinishingPosition, "", "Finishing Position", &g_GameConfig.m_forcedPlayerPosition },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 3), kRow_WTPass, "", "WT Pass", &g_GameConfig.m_allEventsSucceed },
	{ 0.0f, static_cast<float>(kMenuRowHeight * 4), kRow_TestAllStarPower, "", "Test All Star Power", &g_GameConfig.m_testAllStarPower },
};    // 0x00B625A0

// Into the front end: the state chosen says whether this is the demo or the asset viewer (unless the game
// manager keeps its own demo setting); then the front end's trigger and our own stop.
unsigned char g_RaceApp_FrontEndTriggered;                                  // 0x00BC6CD7

unsigned char g_RaceApp_RaceOption;                                           // 0x00BC6CD6  toggled on a race row

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount();

unsigned int AnyPadPressed(unsigned int channel, unsigned int buttons);     // 0x0065D950

RaceApp_FrontEndManager* RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A418

// the shared OnOpen of the managers that only want their per-frame update (callback kind 1)
int RaceApp_FrontEndManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}

// OnPostManagersInitialised: the resource manager opened, input focus on channel 1, the state
// set, the game's tag line flag from -NoTagLine, and the avatars initialised when there are any
// (there are none: both are the avatar manager's stub bodies).
void RaceApp_FrontEndManager::OnPostManagersInitialised()
{
	ResourceManager::Open();
	SlInput::SetFocusChannel(1);
	m_state = kState_WaitDatabase;
	GameManager* const gameManager = GameManager::ms_pSE_RTTI_SINGLETON;
	gameManager->m_showTagLine = SeApp::ms_pSingleton->FindCommandLineArg("NoTagLine") != 0;
	if (SumoAvatarManager::ms_pSE_RTTI_SINGLETON->HasAvatars())
	{
		SumoAvatarManager::ms_pSE_RTTI_SINGLETON->InitialiseAvatars();
	}
}

void RaceApp_FrontEndManager::TriggerFrontEnd()
{
	::cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	if (frontEnd == 0)
	{
		return;
	}
	g_RaceApp_FrontEndTriggered = 0;
	GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
	if (game == 0)
	{
		return;
	}
	if (game->m_demoByFrontEndState == 0)
	{
		cFrontEndManager::m_bIsDemo = game->IsE3Demo() != 0;
	}
	else
	{
		if (m_state == kState_NoDemo)
		{
			game->SetE3Demo(0);
			cFrontEndManager::m_bIsDemo = 0;
			cFrontEndManager::m_bIsAssetViewer = 0;
		}
		else if (m_state == kState_AssetViewer)
		{
			game->SetE3Demo(0);
			cFrontEndManager::m_bIsDemo = 0;
			cFrontEndManager::m_bIsAssetViewer = 1;
		}
		else
		{
			game->SetE3Demo(1);
			cFrontEndManager::m_bIsDemo = 1;
			cFrontEndManager::m_bIsAssetViewer = 0;
		}
	}
	if (game->IsE3Demo() != 0 && GameManager::ms_pSE_RTTI_SINGLETON->m_showTagLine == 0)
	{
		game->ChangeTagString("SONIC & ALL*STARS RACING TRANSFORMED PRE-ALPHA BUILD");
	}
	frontEnd->OnTrigger();
	OnStopTrigger();
}

// loads then saves a test profile through the memory card manager, then leaves the menu
void RaceApp_FrontEndManager::UpdateMenu_TestSaveLoad()
{
	if (g_RaceApp_TestProfile == 0)
	{
		g_RaceApp_TestProfile = new ::cASNProfile();
	}
	if (!g_RaceApp_TestSaveLoadStarted)
	{
		g_RaceApp_TestSaveLoadStep = kTestSaveLoad_StartLoad;
		g_RaceApp_TestSaveLoadStarted = true;
	}
	switch (g_RaceApp_TestSaveLoadStep)
	{
	case kTestSaveLoad_StartLoad:
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoLoad();
		g_RaceApp_TestSaveLoadStep = kTestSaveLoad_WaitLoad;
		break;
	case kTestSaveLoad_WaitLoad:
		if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
		{
			g_RaceApp_TestSaveLoadStep = kTestSaveLoad_StartSave;
		}
		break;
	case kTestSaveLoad_StartSave:
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		g_RaceApp_TestSaveLoadStep = kTestSaveLoad_WaitSave;
		break;
	case kTestSaveLoad_WaitSave:
		if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
		{
			g_RaceApp_TestSaveLoadStep = kTestSaveLoad_Done;
		}
		break;
	case kTestSaveLoad_Done:
		m_state = kState_Idle;
		break;
	}
}

// puts back the set-up saved by OnRaceMode_Select
void RaceApp_FrontEndManager::OnRaceMode_Unselect(unsigned int mode)
{
	g_RaceApp_TrackIndex = g_RaceApp_SavedTrackIndex;
	g_RaceApp_NumRacers = g_RaceApp_SavedNumRacers;
	g_RaceApp_PrivateView = g_RaceApp_SavedPrivateView;
	if (g_RaceApp_SavedNumRacers != -1)
	{
		for (int i = 0; i < 10; ++i)
		{
			g_RaceApp_Cars[i] = g_RaceApp_SavedCars[i];
		}
		g_RaceApp_SavedNumRacers = -1;
	}
	switch (mode)
	{
	case kGameType_SkiesOfArcadia:
	case kGameType_BillyHatcher:
	case kGameType_WiiUPursuit:
		g_RaceApp_PlayerRacer = -1;
		break;
	}
}

void RaceApp_FrontEndManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/Sonic.bmp";
}

static int FindNameInList(const ::std::vector<SlStringT<char> >& list, const char* name)
{
	if (list.size() != 0)
	{
		int index = 0;
		do
		{
			if (strcmp(list[index].GetFilename(), name) == 0)
			{
				return index;
			}
			++index;
		} while (index != static_cast<int>(list.size()));
	}
	return -1;
}

// in line on the PC
inline int RaceApp_FrontEndManager::GetIndexForTrack(const char* name)
{
	return FindNameInList(m_trackList, name);
}

// in line on the PC
inline int RaceApp_FrontEndManager::GetIndexForCar(const char* name)
{
	return FindNameInList(m_carList, name);
}

// OnRaceMode_Select remembers the current set up (track, laps, the ten cars, the racer count;
// restored by OnRaceMode_Unselect), makes sure the multi-racer modes have two racers and sets
// the mode's defaults: the boss / special characters (gilius and four chickenlegblue, beat,
// joemusashi, aiai), the player racer, and the mode's own track (some modes in menu mode 3).
// GetNetworkTypeName names a network game type (internal name, display name; the arena types
// force an arena track, the challenge types use the shinobi track).

void RaceApp_FrontEndManager::OnRaceMode_Select(unsigned int mode)
{
	m_setupSaved = 1;
	g_RaceApp_SavedTrackIndex = g_RaceApp_TrackIndex;
	g_RaceApp_SavedPrivateView = g_RaceApp_PrivateView;
	for (int i = 0; i < 10; ++i)
	{
		g_RaceApp_SavedCars[i] = g_RaceApp_Cars[i];
	}
	g_RaceApp_SavedNumRacers = g_RaceApp_NumRacers;
	switch (mode)
	{
	case kGameType_GoldenAxe:
	case kGameType_SkiesOfArcadia:
	case kGameType_JetSetTag:
	case kGameType_Shinobi:
	case kGameType_BillyHatcher:
	case kGameType_WiiUPursuit:
		if (g_RaceApp_NumRacers < 2)
		{
			g_RaceApp_NumRacers = 2;
		}
		break;
	}
	g_RaceApp_MenuMode = eFrontEndMode_SingleRace;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_SingleRace;
	switch (mode)
	{
	case kGameType_GoldenAxe:
		g_RaceApp_Cars[0] = GetIndexForCar("gilius");
		g_RaceApp_Cars[1] = GetIndexForCar("chickenlegblue");
		g_RaceApp_Cars[2] = GetIndexForCar("chickenlegblue");
		g_RaceApp_Cars[3] = GetIndexForCar("chickenlegblue");
		g_RaceApp_Cars[4] = GetIndexForCar("chickenlegblue");
		g_RaceApp_TrackIndex = GetIndexForTrack("panzerdragoon");
		break;
	case kGameType_SkiesOfArcadia:
		g_RaceApp_PlayerRacer = 0;
		break;
	case kGameType_GP1:
		g_RaceApp_MenuMode = eFrontEndMode_GrandPrix;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
		g_RaceApp_TrackIndex = GetIndexForTrack("seasidehill2");
		break;
	case kGameType_GP2:
		g_RaceApp_MenuMode = eFrontEndMode_GrandPrix;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
		g_RaceApp_TrackIndex = GetIndexForTrack("monkeyball");
		break;
	case kGameType_GP3:
		g_RaceApp_MenuMode = eFrontEndMode_GrandPrix;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
		g_RaceApp_TrackIndex = GetIndexForTrack("nights");
		break;
	case kGameType_GP4:
		g_RaceApp_MenuMode = eFrontEndMode_GrandPrix;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
		g_RaceApp_TrackIndex = GetIndexForTrack("houseofthedead");
		break;
	case kGameType_GP5:
		g_RaceApp_MenuMode = eFrontEndMode_GrandPrix;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
		g_RaceApp_TrackIndex = GetIndexForTrack("classic_d");
		break;
	case kGameType_JetSetTag:
		g_RaceApp_Cars[0] = GetIndexForCar("beat");
		break;
	case kGameType_Shinobi:
		g_RaceApp_Cars[0] = GetIndexForCar("joemusashi");
		break;
	case kGameType_BillyHatcher:
		g_RaceApp_Cars[0] = GetIndexForCar("aiai");
		break;
	case kGameType_WiiUPursuit:
		g_RaceApp_PlayerRacer = g_RaceApp_NumRacers - 1;
		m_setupSaved = 0;
		break;
	}
}

void RaceApp_FrontEndManager::GetGameTypeName(unsigned int type, char* name)
{
	static unsigned int oldIDX = 0xFADEu;                                  // 0x00B62618
	int track = -1;
	g_RaceApp_GameTypeFlag = 0;
	if (name == 0)
	{
		// (writes through the null pointer)
		strcpy(name, "Unknown Mode");
	}
	else if (type < kNumGameTypes)
	{
		strcpy(name, g_RaceApp_GameTypes[type].m_name);
		g_RaceApp_GameTypeFlag = static_cast<unsigned char>(g_RaceApp_GameTypes[type].m_flag);
		track = GetIndexForTrack(g_RaceApp_GameTypes[type].m_track);
	}
	if (oldIDX != type)
	{
		if (track != -1)
		{
			g_RaceApp_TrackIndex = track;
		}
		oldIDX = type;
	}
}

void RaceApp_FrontEndManager::ForceArenaTrack(char* gameType)
{
	int isArena = 0;
	const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[g_RaceApp_TrackIndex].GetFilename());
	if (track != 0)
	{
		isArena = track->m_arena;
	}
	if (gameType != 0)
	{
		if (strcmp(gameType, "Swag") == 0)
		{
			g_RaceApp_TrackIndex = GetIndexForTrack("arena_afterburner_ld");
			return;
		}
		if (strcmp(gameType, "SkiesOfArcadia") == 0)
		{
			g_RaceApp_TrackIndex = GetIndexForTrack("arena_skiesofarcadia_ld");
			return;
		}
		if (strcmp(gameType, "WiiUPursuit") == 0 || strcmp(gameType, "AllStarsMechanic") == 0)
		{
			g_RaceApp_TrackIndex = GetIndexForTrack("panzerdragoon");
			return;
		}
		if (strcmp(gameType, "BillyHatcher") == 0 || strcmp(gameType, "Shinobi") == 0)
		{
			return;
		}
		if (strcmp(gameType, "JetSetTag") == 0)
		{
			g_RaceApp_TrackIndex = GetIndexForTrack("arena_jetsetradio_ld");
			return;
		}
	}
	if (isArena == 0)
	{
		g_RaceApp_TrackIndex = GetIndexForTrack("arena_starlightcarnival_ld");
	}
}

void RaceApp_FrontEndManager::SetupWorldTourEvent(int event)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event = event;
	int type;
	if (g_RaceApp_WorldTourEvent == -1)
	{
		g_RaceApp_MenuMode = eFrontEndMode_SingleRace;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_SingleRace;
		type = kGameType_SingleRace;
	}
	else
	{
		g_RaceApp_MenuMode = eFrontEndMode_WorldTour;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_WorldTour;
		g_RaceApp_GameType = kGameType_FreeDriveNoAI;
		type = kGameType_FreeDriveNoAI;
		for (int i = 0; i < kNumGameTypes; ++i)
		{
			if (g_RaceApp_GameTypes[i].m_eventId == GameDatabase::m_pWTEventsInfo[event].m_eventType)
			{
				type = i;
				break;
			}
		}
	}
	g_RaceApp_GameType = type;
	char name[64];
	GetGameTypeName(g_RaceApp_GameType, name);
	if (g_RaceApp_WorldTourEvent == -1)
	{
		return;
	}
	const int wanted = GameDatabase::m_pWTEventsInfo[event].m_location;
	g_RaceApp_TrackIndex = 0;
	for (int index = 0; index < static_cast<int>(m_trackList.size()); ++index)
	{
		const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[index].GetFilename());
		if (track != 0 && track->m_nameHash == wanted)
		{
			g_RaceApp_TrackIndex = index;
			return;
		}
	}
}

// The sort predicates of the car and track lists: names compared without case over the length of
// the shorter (a name that begins with the other is equal to it). The car list passes its vector
// entries by value.
int RaceApp_NameComesAfter(SlStringT<char> a, SlStringT<char> b)
{
	SlStringT<char> first(a);
	first.SetToLower();
	SlStringT<char> second(b);
	second.SetToLower();
	const unsigned int shortest = second.GetLength() < first.GetLength() ? second.GetLength() : first.GetLength();
	for (unsigned int i = 0; i < shortest; ++i)
	{
		if (first.AsChar()[i] > second.AsChar()[i])
		{
			return 1;
		}
		if (first.AsChar()[i] < second.AsChar()[i])
		{
			return 0;
		}
	}
	return 0;
}

int RaceApp_NameComesBefore(SlStringT<char> a, SlStringT<char> b)
{
	SlStringT<char> first(a);
	first.SetToLower();
	SlStringT<char> second(b);
	second.SetToLower();
	const unsigned int shortest = second.GetLength() < first.GetLength() ? second.GetLength() : first.GetLength();
	for (unsigned int i = 0; i < shortest; ++i)
	{
		if (first.AsChar()[i] < second.AsChar()[i])
		{
			return 1;
		}
		if (first.AsChar()[i] > second.AsChar()[i])
		{
			return 0;
		}
	}
	return 0;
}

// moves a menu cursor between min and count-1 (wrapping when asked) with the pads (pad -1 = all
// of them) and the touch screen. Returns 1 on select, 2 / 3 on left / right (when the menu has
// side buttons), otherwise 0.
int RaceApp_FrontEndManager::HandleCursorMovement(int& cursor, int min, int count, bool wrap, bool held, unsigned int pad)
{
	static float time = 0.0f;                                              // 0x00BC6E18
	bool up = false;
	bool down = false;
	bool stickUp = false;
	bool stickDown = false;
	bool select = false;
	bool left = false;
	bool right = false;
	if (pad == 0xFFFFFFFF)
	{
		for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
		{
			const unsigned int listed = static_cast<unsigned int>(g_pInputDevices->size());
			if (listed == 0 || i >= listed || (*g_pInputDevices)[i] == 0)
			{
				continue;
			}
			SlInputDevice* const device = (*g_pInputDevices)[i];
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_DPadUp) != 0 ||
				(held && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadUp) != 0))
			{
				up = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_DPadDown) != 0 ||
				(held && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadDown) != 0))
			{
				down = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_A) != 0 ||
				(device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_Start) != 0)
			{
				select = true;
				g_RaceApp_SelectingPad = i;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_X) != 0)
			{
				left = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_Y) != 0)
			{
				right = true;
			}
			if (0.1f < device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_stickY)
			{
				stickUp = true;
			}
			if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_stickY < -0.1f)
			{
				stickDown = true;
			}
			if (g_pTouchScreenDevice != 0 && g_pTouchScreenDevice->m_touchConnected != 0)
			{
				SlTouchPad* const touch = g_pTouchScreenDevice->m_pTouchPads[0];
				if (touch != 0)
				{
					for (int i = 0; i < static_cast<int>(touch->m_eventCounts[1]); ++i)
					{
						const unsigned short id = (i < 0 || static_cast<int>(touch->m_eventCounts[1]) <= i)
							? 0
							: touch->m_events[1][i];
						const SlTouch* const position = touch->GetTouch(id, 1);
						if (position == 0)
						{
							continue;
						}
						const float x = position->m_x / static_cast<float>(static_cast<unsigned int>(SeApp::ms_pSingleton->m_settings.m_width)) * 1000.0f;
						const float y = position->m_y / static_cast<float>(static_cast<unsigned int>(SeApp::ms_pSingleton->m_settings.m_height)) * 1000.0f;
						if (0.0f <= y && y <= 100.0f)
						{
							up = true;
						}
						else if (900.0f <= y && y <= 1000.0f)
						{
							down = true;
						}
						else if (y >= 300.0f && y <= 700.0f)
						{
							if (200.0f <= x && x <= 800.0f)
							{
								select = true;
								g_RaceApp_SelectingPad = 0;
							}
							else if (0.0f <= x && x <= 200.0f)
							{
								left = true;
							}
							else if (800.0f <= x && x <= 1000.0f)
							{
								right = true;
							}
						}
					}
				}
			}
		}
	}
	else
	{
		g_RaceApp_SelectingPad = pad;
		const unsigned int listed = static_cast<unsigned int>(g_pInputDevices->size());
		if (listed != 0 && pad < listed && (*g_pInputDevices)[pad] != 0)
		{
			SlInputDevice* const device = (*g_pInputDevices)[pad];
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_DPadUp) != 0 ||
				(held && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadUp) != 0))
			{
				up = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_DPadDown) != 0 ||
				(held && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadDown) != 0))
			{
				down = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_A) != 0 ||
				(device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_Start) != 0)
			{
				select = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_X) != 0)
			{
				left = true;
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_released & SlGamepadButton_Y) != 0)
			{
				right = true;
			}
			if (0.1f < device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_stickY)
			{
				stickUp = true;
			}
			if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_stickY < -0.1f)
			{
				stickDown = true;
			}
			if (g_pTouchScreenDevice != 0 && g_pTouchScreenDevice->m_touchConnected != 0)
			{
				SlTouchPad* const touch = g_pTouchScreenDevice->m_pTouchPads[0];
				if (touch != 0)
				{
					for (int i = 0; i < static_cast<int>(touch->m_eventCounts[1]); ++i)
					{
						const unsigned short id = (i < 0 || static_cast<int>(touch->m_eventCounts[1]) <= i)
							? 0
							: touch->m_events[1][i];
						const SlTouch* const position = touch->GetTouch(id, 1);
						if (position == 0)
						{
							continue;
						}
						const float x = position->m_x / static_cast<float>(static_cast<unsigned int>(SeApp::ms_pSingleton->m_settings.m_width)) * 1000.0f;
						const float y = position->m_y / static_cast<float>(static_cast<unsigned int>(SeApp::ms_pSingleton->m_settings.m_height)) * 1000.0f;
						if (0.0f <= y && y <= 100.0f)
						{
							up = true;
						}
						else if (900.0f <= y && y <= 1000.0f)
						{
							down = true;
						}
						else if (y >= 300.0f && y <= 700.0f)
						{
							if (200.0f <= x && x <= 800.0f)
							{
								select = true;
								g_RaceApp_SelectingPad = 0;
							}
							else if (0.0f <= x && x <= 100.0f)
							{
								left = true;
							}
							else if (900.0f <= x && x <= 1000.0f)
							{
								right = true;
							}
						}
					}
				}
			}
		}
	}

	// the stick moves the cursor every 0.15 s
	if (!(time > 0.0f))
	{
		if (stickUp)
		{
			time = 0.15f;
			up = true;
		}
		if (stickDown)
		{
			time = 0.15f;
			down = true;
		}
	}
	else
	{
		time -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}

	if (up)
	{
		if (min < cursor)
		{
			cursor = cursor - 1;
		}
		else if (wrap)
		{
			cursor = count - 1;
		}
	}
	if (down)
	{
		if (cursor < count - 1)
		{
			++cursor;
		}
		else if (wrap)
		{
			cursor = 0;
		}
	}
	if (select)
	{
		return 1;
	}
	if (m_playtestDemo == 0)
	{
		if (left)
		{
			return 2;
		}
		if (right)
		{
			return 3;
		}
	}
	return 0;
}

// the cursor goes over the ten racers; picking one goes on to menu state 0xB
void RaceApp_FrontEndManager::UpdateMenu_SelectSpecificPlayer()
{
	if (HandleCursorMovement(m_uSpecificPlayer, 0, 10, true, false, 0xFFFFFFFFu) != 0)
	{
		m_state = kState_SelectCar;
	}
}

// The cursor over the car list; once chosen the car goes to the network game (a local game goes
// back to the setup page), and the online page leaves when the server confirmed it.
void RaceApp_FrontEndManager::UpdateMenu_SelectCar()
{
	if (HandleCursorMovement(g_RaceApp_Cars[m_uSpecificPlayer], 0, static_cast<int>(m_carList.size()), true, false, m_networkLocalPlayer) != 0)
	{
		if (m_state == kState_NetSelectCar)
		{
			const RacerInfo* const racer = GameDatabase::GetRacer(m_carList[g_RaceApp_Cars[0]].GetFilename());
			if (racer != 0)
			{
				Network_RequestLocalCharacter(m_networkLocalPlayer, static_cast<unsigned int>(racer->m_networkId));
			}
		}
		else
		{
			m_state = kState_MainMenu;
		}
	}
	if (m_state == kState_NetSelectCar && Network_IsLocalCharacterConfirmed(m_networkLocalPlayer))
	{
		m_networkLocalPlayer = 0;
		m_state = kState_NetLobby;
	}
}

void RaceApp_FrontEndManager::UpdateMenu_SelectTrack()
{
	if (HandleCursorMovement(g_RaceApp_TrackIndex, 0, static_cast<int>(m_trackList.size()), true, false, 0xFFFFFFFFu) == 0)
	{
		return;
	}
	if (m_state == kState_NetSelectTrack)
	{
		const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[g_RaceApp_TrackIndex].GetFilename());
		if (track != 0)
		{
			Network_SetGameTrack(static_cast<unsigned int>(track->m_networkId));
		}
		m_state = kState_NetLobby;
		return;
	}
	m_state = kState_MainMenu;
}

void RaceApp_FrontEndManager::UpdateMenu_SelectGameProfile()
{
	const int count = static_cast<int>(m_profileList.size());
	if (HandleCursorMovement(m_uSelectedGameProfile, 0, count, true, false, 0xFFFFFFFF) != 0)
	{
		m_state = kState_MainMenu;
	}
}

// The replay list: on a pick the network manager's replay is created and loads the picked file
// from Data\\replays; the music and the voices are muted for it and the front end moves on.

void RaceApp_FrontEndManager::UpdateMenu_SelectReplay()
{
	if (HandleCursorMovement(g_RaceApp_MenuStep, 0, static_cast<int>(m_replayFiles.size()), true, false, 0xFFFFFFFFu) == 0)
	{
		return;
	}
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->CreateNetReplay();
	RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
	if (replay == 0)
	{
		return;
	}
	SlStringT<char> path;
	path.Sprintf("Data\\replays\\%s", m_replayFiles[g_RaceApp_MenuStep].AsChar());
	replay->LoadReplay(SlStringT<char>(path));
	m_state = kState_ReplayStart;
	SlAudio_Wwise::SetRTPCValue("Music_Volume", 0.0f, 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue("Character_Voice_Volume", 0.0f, 0xFFFFFFFF);
}

// The cheats menu: selecting a row changes its setting, and backing out returns to the main menu.
void RaceApp_FrontEndManager::UpdateMenu_Cheats()
{
	const int result = HandleCursorMovement(m_menuCursor, 0, 5, true, false, 0xFFFFFFFFu);
	if (result == 2)
	{
		m_state = kState_MainMenu;
		return;
	}
	if (result != 1)
	{
		return;
	}
	switch (g_RaceApp_CheatMenu[m_menuCursor].m_id)
	{
	case kRow_RaceEndsImmediately:
		g_GameConfig.m_forceRaceComplete = g_GameConfig.m_forceRaceComplete == 0;
		if (g_GameConfig.m_forceRaceComplete != 0)
		{
			g_GameConfig.m_debugOneLapRace = 0;
		}
		break;
	case kRow_RaceEndsAfterOneLap:
		g_GameConfig.m_debugOneLapRace = g_GameConfig.m_debugOneLapRace == 0;
		if (g_GameConfig.m_debugOneLapRace != 0)
		{
			g_GameConfig.m_forceRaceComplete = 0;
		}
		break;
	case kRow_FinishingPosition:
		++g_GameConfig.m_forcedPlayerPosition;
		if (g_GameConfig.m_forcedPlayerPosition > 10)
		{
			g_GameConfig.m_forcedPlayerPosition = 0;
		}
		break;
	case kRow_WTPass:
		g_GameConfig.m_allEventsSucceed = g_GameConfig.m_allEventsSucceed == 0;
		break;
	case kRow_TestAllStarPower:
		g_GameConfig.m_testAllStarPower = g_GameConfig.m_testAllStarPower == 0;
		break;
	}
}

// The race setup menu: "Start Game" goes to the countdown states; the rest step their settings,
// laps through 0..5 and the AI count through -1 (the default) up to what the racers leave free.
void RaceApp_FrontEndManager::UpdateMenu_RaceSetup()
{
	const int result = HandleCursorMovement(m_menuCursor, 0, 4, true, false, 0xFFFFFFFFu);
	if (result == 2)
	{
		m_state = kState_MainMenu;
		return;
	}
	if (result != 1)
	{
		return;
	}
	switch (g_RaceApp_RaceSetupMenu[m_menuCursor].m_id)
	{
	case kRow_RaceStart:
		m_state = kState_RaceStart;
		break;
	case kRow_NetRaceStart:
		m_state = kState_NetRaceStart;
		break;
	case kRow_ReplayStart:
		m_state = kState_ReplayStart;
		break;
	case kRow_NumLaps:
		if (g_RaceApp_NumLaps < 0)
		{
			g_RaceApp_NumLaps = 0;
		}
		++g_RaceApp_NumLaps;
		if (g_RaceApp_NumLaps > 5)
		{
			g_RaceApp_NumLaps = 0;
		}
		break;
	case kRow_NumAI:
		if (g_RaceApp_NumAI < 0)
		{
			g_RaceApp_NumAI = 0;
		}
		else
		{
			++g_RaceApp_NumAI;
		}
		if (g_RaceApp_NumAI > 10 - g_RaceApp_NumRacers)
		{
			g_RaceApp_NumAI = -1;
		}
		break;
	case kRow_AllAI:
		g_RaceApp_AllAI = g_RaceApp_AllAI == 0;
		break;
	}
}

// back (0x80) returns to the main menu; accept (0x10) or the end of the countdown starts the game
void RaceApp_FrontEndManager::UpdateMenu_StartGameCountdown()
{
	SlInputDevice* const device = SlInput::GetInputDevice(0);
	m_countdownTime -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_B) != 0)
	{
		m_state = kState_MainMenu;
	}
	if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_A) != 0 || m_countdownTime <= 0.0f)
	{
		m_state = kState_RaceStart;
	}
}

void RaceApp_FrontEndManager::UpdateMenu_Main()
{
	const int result = HandleCursorMovement(m_mainCursor, 0, g_RaceApp_EventCount, true, false, 0xFFFFFFFFu);
	if (result == kMenuSelect ||
		(result == kMenuBack && (g_RaceApp_EventTable[m_mainCursor].m_id == kRow_Race ||
			g_RaceApp_EventTable[m_mainCursor].m_id == kRow_GameMode ||
			g_RaceApp_EventTable[m_mainCursor].m_id == kRow_WorldTourEvent)))
	{
		const int gameType = g_RaceApp_GameType;
		switch (g_RaceApp_EventTable[m_mainCursor].m_id)
		{
		case kRow_Race:
			m_state = result == kMenuSelect ? kState_RaceStart : kState_RaceSetup;
			if (m_mainCursor == 1 || m_mainCursor == 2)
			{
				g_RaceApp_GameTypeFlag = 0;
			}
			break;
		case kRow_GameMode:
			OnRaceMode_Unselect(g_RaceApp_GameType);
			if (result == kMenuSelect)
			{
				g_RaceApp_GameType = gameType + 1;
				OnRaceMode_Select(g_RaceApp_GameType);
				if (g_RaceApp_GameType >= kNumGameTypes)
				{
					g_RaceApp_GameType = 0;
				}
				return;
			}
			g_RaceApp_GameType = gameType - 1;
			OnRaceMode_Select(g_RaceApp_GameType);
			if (g_RaceApp_GameType < 0)
			{
				g_RaceApp_GameType = kNumGameTypes - 1;
			}
			break;
		case kRow_StartGame:
			m_state = kRow_StartGame;
			break;
		case kRow_SelectCar:
			m_state = kRow_SelectCar;
			break;
		case kRow_AnimViewer:
			m_state = kRow_AnimViewer;
			break;
		case kRow_FrontEnd:
			m_state = kRow_FrontEnd;
			break;
		case kRow_NoDemo:
			m_state = kRow_NoDemo;
			break;
		case kRow_Demo:
			m_state = kRow_Demo;
			break;
		case kRow_AssetViewer:
			m_state = kRow_AssetViewer;
			break;
		case kRow_PlayReplay:
			m_state = kRow_PlayReplay;
			break;
		case kRow_SaveLoad:
			m_state = kRow_SaveLoad;
			break;
		case kRow_Profile:
			m_state = kRow_Profile;
			break;
		case kRow_SendInvite:
			m_state = kRow_SendInvite;
			break;
		case kRow_ReadInvites:
			m_state = kRow_ReadInvites;
			break;
		case kRow_Leaderboards:
			m_state = kRow_Leaderboards;
			break;
		case kRow_Character:
			m_state = kRow_Character;
			break;
		case kRow_QAHelpers:
			m_state = kRow_QAHelpers;
			break;
		case kRow_Track:
			if (m_playtestDemo == 0 || g_RaceApp_WorldTourEvent == -1)
			{
				m_state = kRow_Track;
			}
			break;
		case kRow_Mirror:
			g_RaceApp_Mirrored = g_RaceApp_Mirrored == 0;
			break;
		case kRow_SplitScreenTracks:
			g_RaceApp_SplitScreenTracks = g_RaceApp_SplitScreenTracks == 0;
			break;
		case kRow_SplitScreenFps:
			g_RaceApp_SplitScreenFpsTest = g_RaceApp_SplitScreenFpsTest == 0;
			break;
		case kRow_PrivateView:
			++g_RaceApp_PrivateView;
			if (g_RaceApp_PrivateView > g_RaceApp_NumRacers - 1)
			{
				g_RaceApp_PrivateView = g_RaceApp_NumRacers > 4 ? 0 : -1;
			}
			break;
		case kRow_Players:
			++g_RaceApp_NumRacers;
			if (g_RaceApp_NumRacers > 4)
			{
				g_RaceApp_NumRacers = 1;
			}
			if (g_RaceApp_GameType == kGameType_WiiUPursuit)
			{
				g_RaceApp_PrivateView = g_RaceApp_NumRacers - 1;
				g_RaceApp_PlayerRacer = g_RaceApp_PrivateView;
			}
			break;
		case kRow_MenuMode:
			if (g_RaceApp_MenuMode < eFrontEndMode_PartyPlay)
			{
				++g_RaceApp_MenuMode;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = g_RaceApp_MenuMode;
			}
			else
			{
				g_RaceApp_MenuMode = eFrontEndMode_None;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_None;
			}
			break;
		case kRow_Lan:
			g_RaceApp_UseLan = g_RaceApp_UseLan == 0;
			break;
		case kRow_CreateNetwork:
			RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
			m_state = kRow_CreateNetwork;
			break;
		case kRow_JoinNetwork:
			RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
			m_state = kRow_JoinNetwork;
			break;
		case kRow_CarClass:
			if (g_RaceApp_Difficulty == 4)
			{
				g_RaceApp_Difficulty = 0;
			}
			else
			{
				++g_RaceApp_Difficulty;
			}
			break;
		case kRow_Difficulty:
			if (g_RaceApp_DemoDifficulty == 3)
			{
				g_RaceApp_DemoDifficulty = 0;
			}
			else
			{
				++g_RaceApp_DemoDifficulty;
			}
			break;
		case kRow_WorldTourEvent:
		{
			int event;
			if (m_playtestDemo == 0)
			{
				if (result == kMenuSelect)
				{
					event = ++g_RaceApp_WorldTourEvent;
					if (event >= static_cast<int>(GameDatabase::m_uNumWTEvents))
					{
						event = -1;
						g_RaceApp_WorldTourEvent = event;
					}
				}
				else
				{
					event = --g_RaceApp_WorldTourEvent;
					if (event < -1)
					{
						event = static_cast<int>(GameDatabase::m_uNumWTEvents) - 1;
						g_RaceApp_WorldTourEvent = event;
					}
				}
			}
			else
			{
				++g_RaceApp_WorldTourEvent;
				if (g_RaceApp_WorldTourEvent < 2)
				{
					event = g_RaceApp_PlaytestEvents[g_RaceApp_WorldTourEvent].m_event;
				}
				else
				{
					g_RaceApp_WorldTourEvent = -1;
					event = -1;
				}
			}
			SetupWorldTourEvent(event);
			break;
		}
		}
	}
	if (result == kMenuOption)
	{
		const int id = g_RaceApp_EventTable[m_mainCursor].m_id;
		if (id == kRow_Race)
		{
			if (m_playtestDemo == 0)
			{
				g_RaceApp_RaceOption = g_RaceApp_RaceOption == 0;
				return;
			}
		}
		else if (id == kRow_CreateNetwork || id == kRow_JoinNetwork)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->m_networkAltStart = GameManager::ms_pSE_RTTI_SINGLETON->m_networkAltStart == 0;
		}
	}
}

// non-zero when any pad has one of the buttons pressed on the channel
unsigned int AnyPadPressed(unsigned int channel, unsigned int buttons)
{
	unsigned int pressed = 0;
	for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
	{
		const unsigned int listed = g_pInputDevices != 0 ? static_cast<unsigned int>(g_pInputDevices->size()) : 0;
		SlInputDevice* const device = listed != 0 && i < listed ? (*g_pInputDevices)[i] : 0;
		if (device != 0 &&
			(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & buttons) != 0)
		{
			pressed |= 1;
		}
	}
	return pressed;
}

// The debug front end's online game: back (0x80) leaves to the main menu; signed out -> the sign-in
// flow; a network error ends in state 10. Create (0x27) edits the options (up/down change the row
// under the cursor, clamped: game type 0..16, track, 2..10 players, private slots up to the players,
// 0..9 CPUs; select creates the game); search (0x28) and quick join (0x29) search for matches, quick
// join taking the first found, search listing them (select joins, 2 searches again). Once joined
// the lobby: the host starts the countdown (0x400), invites (0x800), hands the host (0x1000),
// requests a licence (0x4000) or moves the cursor; others notify the host (0x40); select (0x10) on a
// pad picks its local player for the character select. In game the track and humans are taken over
// (state 0x1E). Voting: the host offers three tracks; the first pad votes right / left and confirms.
void RaceApp_FrontEndManager::UpdateMenu_NetGame()
{
	const SumoPlatform_Platform* const platform = SumoPlatform::GetInstance()->m_pPlatform;
	if (platform->m_online == 0 || platform->m_signingIn != 0)
	{
		return;
	}
	SlInputDevice* const pad = SlInput::GetInputDevice(0);
	if (AnyPadPressed(kMenuChannel, SlGamepadButton_B) != 0)
	{
		m_onlineState = kNet_Start;
		m_state = kState_MainMenu;
		Network_Reset(true);
		return;
	}
	if (!PartyManager::IsNetworkAvailableForMaster(g_RaceApp_UseLan != 0))
	{
		PartyManager::SignInFlow(PartyManager::kFlow_Party, g_RaceApp_UseLan != 0, 0);
		return;
	}
	if (Network_IsError())
	{
		m_onlineState = kNet_Error;
	}
	switch (m_onlineState)
	{
	case kNet_Start:
		if (m_state == kState_CreateNetwork)
		{
			m_netOptionCursor = kNetOption_GameType;
			m_netPlayerMax = 10;
			m_netPrivateMax = 0;
			if (GameManager::ms_pSE_RTTI_SINGLETON == 0 || GameManager::ms_pSE_RTTI_SINGLETON->m_takeover == 0)
			{
				m_netComMax = 0;
			}
			else
			{
				m_netComMax = 10;
			}
			m_netGameType = 0;
			m_onlineState = kNet_Options;
		}
		else if (m_state == kState_JoinNetwork || m_state == kState_SearchNetwork)
		{
			Network_Init();
			const SumoNet::NetMatchOptionsState options;
			Network_StartGameSearch(g_RaceApp_UseLan != 0, static_cast<unsigned char>(Network_GetPadMask(g_RaceApp_UseLan != 0)),
				options, false);
			m_onlineState = kNet_Searching;
		}
		break;
	case kNet_Options:
	{
		if (HandleCursorMovement(m_netOptionCursor, 0, kNumNetOptions, true, false, 0xFFFFFFFFu) != 0)
		{
			const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[g_RaceApp_TrackIndex].GetFilename());
			const unsigned int levelId = track != 0 ? static_cast<unsigned int>(track->m_networkId) : 0;
			Network_Init();
			Network_CreateGame(g_RaceApp_UseLan != 0, static_cast<unsigned char>(Network_GetPadMask(g_RaceApp_UseLan != 0)),
				levelId, m_netGameType, 0, m_netPlayerMax, m_netPrivateMax, m_netComMax, 0, 0);
			m_onlineState = kNet_Creating;
		}
		const unsigned int right = AnyPadPressed(kMenuChannel, SlGamepadButton_DPadRight);
		const unsigned int left = AnyPadPressed(kMenuChannel, SlGamepadButton_DPadLeft);
		if (right != 0 || left != 0)
		{
			switch (m_netOptionCursor)
			{
			case kNetOption_GameType:
				if (right != 0)
				{
					++m_netGameType;
				}
				else
				{
					--m_netGameType;
				}
				break;
			case kNetOption_Track:
				if (right != 0)
				{
					++g_RaceApp_TrackIndex;
				}
				else
				{
					--g_RaceApp_TrackIndex;
				}
				break;
			case kNetOption_Players:
				if (right != 0)
				{
					++m_netPlayerMax;
				}
				else
				{
					--m_netPlayerMax;
				}
				break;
			case kNetOption_Private:
				if (right != 0)
				{
					++m_netPrivateMax;
				}
				else
				{
					--m_netPrivateMax;
				}
				break;
			case kNetOption_Cpus:
				if (right != 0)
				{
					++m_netComMax;
				}
				else
				{
					--m_netComMax;
				}
				break;
			}
		}
		m_netGameType = m_netGameType < 0 ? 0 : (m_netGameType > 16 ? 16 : m_netGameType);
		if (g_RaceApp_TrackIndex < 0)
		{
			g_RaceApp_TrackIndex = 0;
		}
		else
		{
			const int last = static_cast<int>(m_trackList.size()) - 1;
			if (g_RaceApp_TrackIndex > last)
			{
				g_RaceApp_TrackIndex = last;
			}
		}
		m_netPlayerMax = m_netPlayerMax < 2 ? 2 : (m_netPlayerMax > 10 ? 10 : m_netPlayerMax);
		m_netPrivateMax = m_netPrivateMax < 0 ? 0 : (m_netPrivateMax > m_netPlayerMax ? m_netPlayerMax : m_netPrivateMax);
		if (m_netComMax < 0)
		{
			m_netComMax = 0;
		}
		else
		{
			m_netComMax = m_netComMax > 9 ? 9 : m_netComMax;
		}
		break;
	}
	case kNet_Creating:
		if (Network_IsJoinedGame())
		{
			m_netLobbyCursor = 0;
			m_netVote = -1;
			m_state = kState_NetLobby;
			m_onlineState = kNet_Lobby;
		}
		break;
	case kNet_Searching:
		if (!Network_IsNotSearching())
		{
			break;
		}
		Network_SortMatchesFound();
		if (m_state != kState_SearchNetwork || Network_GetFoundNum() == 0)
		{
			m_netMatchCursor = 0;
			m_onlineState = kNet_PickMatch;
			break;
		}
		Network_JoinSearchResultGame(g_RaceApp_UseLan != 0, 0, static_cast<unsigned char>(Network_GetPadMask(g_RaceApp_UseLan != 0)), true);
		m_onlineState = kNet_Joining;
		break;
	case kNet_PickMatch:
	{
		const int picked = HandleCursorMovement(m_netMatchCursor, 0, Network_GetFoundNum(), true, false, 0xFFFFFFFFu);
		if (picked == 0)
		{
			break;
		}
		if (picked != 2 || m_state == kState_SearchNetwork)
		{
			if (Network_GetFoundNum() == 0)
			{
				break;
			}
			Network_JoinSearchResultGame(g_RaceApp_UseLan != 0, static_cast<unsigned int>(m_netMatchCursor),
				static_cast<unsigned char>(Network_GetPadMask(g_RaceApp_UseLan != 0)), false);
			m_onlineState = kNet_Joining;
			break;
		}
		const SumoNet::NetMatchOptionsState options;
		Network_StartGameSearch(g_RaceApp_UseLan != 0, static_cast<unsigned char>(Network_GetPadMask(g_RaceApp_UseLan != 0)),
			options, false);
		m_onlineState = kNet_Searching;
		break;
	}
	case kNet_Joining:
		if (Network_IsJoinedGame())
		{
			m_netLobbyCursor = 0;
			m_netVote = -1;
			m_state = kState_NetLobby;
			m_onlineState = kNet_Lobby;
		}
		break;
	case kNet_Lobby:
		if (Network_AmIHost() && AnyPadPressed(kMenuChannel, SlGamepadButton_Start) != 0)
		{
			Network_StartGameCountDown(10);
		}
		if (Network_IsGameStarted() && Network_AmIInGame())
		{
			const TrackInfo* const track = GameDatabase::GetTrackFromNetworkID(static_cast<int>(Network_GetGameTrack()));
			if (track != 0)
			{
				g_RaceApp_TrackIndex = GetIndexForTrack(track->m_pTrackDirectory);
				g_RaceApp_NumRacers = Network_GetNumHumanPlayers();
				m_state = kState_NetRaceStart;
				m_onlineState = kNet_InGame;
			}
		}
		else if (AnyPadPressed(kMenuChannel, SlGamepadButton_Back) != 0)
		{
			if (!Network_IsGameStarted())
			{
				Network_ShowInviteUI(0);
			}
		}
		else if (AnyPadPressed(kMenuChannel, SlGamepadButton_Y) != 0)
		{
			if (!Network_IsGameStarted())
			{
				if (!Network_AmIHost())
				{
					Network_ClientMatchNotify();
				}
				else
				{
					m_state = kState_NetSelectTrack;
				}
			}
		}
		else
		{
			for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
			{
				if (SlInput::GetInputDevice(i)->IsChannelPressed(kMenuChannel, SlGamepadButton_A) && !Network_IsGameStarted())
				{
					m_networkLocalPlayer = i;
					Network_ClearLocalCharacter(i);
					m_state = kState_NetSelectCar;
					break;
				}
			}
		}
		if (Network_AmIHost() && !Network_IsGameStarted())
		{
			if (AnyPadPressed(kMenuChannel, SlGamepadButton_LeftTrigger) != 0)
			{
				Network_LobbyTransferHost(static_cast<unsigned int>(m_netLobbyCursor));
			}
			else if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_RightTrigger))
			{
				if (!Network_LobbyIsLocal(static_cast<unsigned int>(m_netLobbyCursor)))
				{
					Network_LobbyRequestLicence(static_cast<unsigned int>(m_netLobbyCursor));
				}
			}
			else
			{
				HandleCursorMovement(m_netLobbyCursor, 0, Network_LobbyGetNumPlayers(), true, false, 0xFFFFFFFFu);
			}
		}
		if (Network_IsVoting())
		{
			m_onlineState = kNet_Vote;
		}
		break;
	case kNet_Voting:
		if (Network_AmIHost())
		{
			const unsigned int option0 = static_cast<unsigned int>(GameDatabase::GetTrack("panzerdragoon")->m_networkId);
			const unsigned int option1 = static_cast<unsigned int>(GameDatabase::GetTrack("monkeyball")->m_networkId);
			Network_SetGameVoteOptions(option0, option1, static_cast<unsigned int>(GameDatabase::GetTrack("goldenaxe")->m_networkId));
			Network_StartVoteCountDown(10);
		}
		if (Network_IsVoting())
		{
			m_onlineState = kNet_Vote;
		}
		break;
	case kNet_Vote:
		if (pad != 0)
		{
			if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kMenuChannel)].m_stickX > 0.0f || pad->IsChannelDown(kMenuChannel, SlGamepadButton_DPadRight))
			{
				m_netVote = 1;
			}
			else if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kMenuChannel)].m_stickX < 0.0f || pad->IsChannelDown(kMenuChannel, SlGamepadButton_DPadLeft))
			{
				m_netVote = 0;
			}
			if (pad->IsChannelDown(kMenuChannel, SlGamepadButton_A) && m_netVote >= 0)
			{
				Network_SetLocalVoteOption(0, static_cast<unsigned int>(m_netVote));
			}
		}
		if (!Network_IsVoting())
		{
			m_onlineState = kNet_Lobby;
		}
		break;
	}
}

// UpdateMenu_TestLeaderboards: a debug menu that drives the leaderboards with the first pad. Back (0x80) leaves it
// (through a release when the test started). The pad signs in when the network is down. The test opens the boards,
// reads the first page (a random score of 100..9999 ready); then up / down page through the records, left / right
// (0x1 / 0x2) pick board 0 or 1, 0x1000 draws a new score, 0x4000 the next filter (of three), select (0x10) writes
// the score with test user data, 0x20 writes an attachment and 0x40 reads again. Each read, write or attachment is
// followed until it ends: then the page is read again (an attachment write reads the player's attachment back
// first); a failure (or a network error) waits for select.
void RaceApp_FrontEndManager::UpdateMenu_TestLeaderboards()
{
	const SumoPlatform_Platform* const platform = SumoPlatform::GetInstance()->m_pPlatform;
	if (platform->m_online == 0 || platform->m_signingIn != 0)
	{
		return;
	}
	SlInputDevice* const pad = SlInput::GetInputDevice(0);
	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_B) != 0)
	{
		if (m_testBoardState != kTestBoard_Start)
		{
			m_testBoardState = kTestBoard_Leave;
			return;
		}
		m_state = kState_MainMenu;
		return;
	}
	if (!PartyManager::IsNetworkAvailableForMaster(false))
	{
		PartyManager::SignInFlow(PartyManager::kFlow_Party, false, 0);
		return;
	}
	if (Network_IsError())
	{
		m_testBoardState = kTestBoard_Failed;
	}
	int result;
	switch (m_testBoardState)
	{
	case kTestBoard_Start:
		m_testBoardState = kTestBoard_WaitNetwork;
		return;
	case kTestBoard_WaitNetwork:
		if (PartyManager::IsNetworkAvailableForMaster(false))
		{
			m_testBoardState = kTestBoard_Open;
			return;
		}
		return;
	case kTestBoard_Open:
		Leaderboards_Init();
		m_testScore = g_RaceApp_TestRandom.genrand_u32() % 9900 + 100;
		m_testBoardState = Leaderboards_StartRead(LeaderboardMode_Race, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		return;
	case kTestBoard_Leave:
		Leaderboards_Release();
		m_testBoardSize = 0;
		m_testBoard = 0;
		m_testFilter = 0;
		m_testBoardState = kTestBoard_Start;
		m_state = kState_MainMenu;
		return;
	case kTestBoard_Idle:
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_DPadLeft))
		{
			m_testBoardState = Leaderboards_StartReadPrevious(m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_DPadRight))
		{
			m_testBoardState = Leaderboards_StartReadNext(m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_DPadUp) && 0 < m_testBoard)
		{
			--m_testBoard;
			m_testBoardState = Leaderboards_StartRead(kTestBoards, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_DPadDown) && m_testBoard < 1)
		{
			++m_testBoard;
			m_testBoardState = Leaderboards_StartRead(kTestBoards, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_LeftTrigger))
		{
			m_testScore = g_RaceApp_TestRandom.genrand_u32() % 9900 + 100;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_RightTrigger) && ++m_testFilter == kNumFilters)
		{
			m_testFilter = 0;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_A))
		{
			SumoNet::NetBoards::UserData userData = { 5, 1, 0, 0, 0, 0, 0, 0, 0, 0 };
			m_testBoardState = Leaderboards_StartWrite(kTestBoards, m_testBoard, m_testScore, &userData) == -1 ? kTestBoard_Failed : kTestBoard_Writing;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_X))
		{
			m_testBoardState = Leaderboards_StartWriteAttachment(kTestBoards, m_testBoard, m_testScore, g_RaceApp_TestAttachment, sizeof(g_RaceApp_TestAttachment)) != -1
				? kTestBoard_WritingAttachment
				: kTestBoard_Failed;
		}
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_Y))
		{
			m_testBoardState = Leaderboards_StartRead(kTestBoards, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
			return;
		}
		return;
	case kTestBoard_Reading:
		result = Leaderboards_UpdateRead(kTestBoards, m_testBoard, m_testFilter);
		if (result == 1)
		{
			m_testBoardSize = Leaderboards_GetTableSize(m_testFilter);
			m_testBoardState = kTestBoard_Idle;
			return;
		}
		break;
	case kTestBoard_ReadingAttachment:
		Leaderboards_GetMyRecordNumber(m_testFilter);
		result = Leaderboards_UpdateReadAttachment(kTestBoards, m_testBoard);
		if (result == 1)
		{
			m_testBoardState = Leaderboards_StartRead(kTestBoards, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		break;
	case kTestBoard_Writing:
		result = Leaderboards_UpdateWrite();
		if (result == 1)
		{
			m_testBoardState = Leaderboards_StartRead(kTestBoards, m_testBoard, m_testFilter) == -1 ? kTestBoard_Failed : kTestBoard_Reading;
		}
		break;
	case kTestBoard_WritingAttachment:
		result = Leaderboards_UpdateWriteAttachment();
		if (result == 1)
		{
			SumoNet::NetOnlineId* const id = Leaderboards_GetOnlineId(m_testFilter, Leaderboards_GetMyRecordNumber(m_testFilter));
			m_testBoardState = Leaderboards_StartReadAttachment(kTestBoards, m_testBoard, m_testFilter, id) != -1 ? kTestBoard_ReadingAttachment
				: kTestBoard_Failed;
		}
		break;
	case kTestBoard_Failed:
		if (pad->IsChannelPressed(kMenuChannel, SlGamepadButton_A))
		{
			m_testBoardState = kTestBoard_Idle;
		}
		return;
	default:
		return;
	}
	if (result == -1)
	{
		m_testBoardState = kTestBoard_Failed;
	}
}

void RaceApp_FrontEndManager::GetNetworkTypeName(unsigned int type, char* name, char* display)
{
	g_RaceApp_GameTypeFlag = 0;
	if (name == 0 || type == NetGameType_None)
	{
		return;
	}
	switch (type)
	{
	case NetGameType_NetworkRace:
		strcpy(name, "NetworkRace");
		strcpy(display, "Network Race (Track)");
		break;
	case NetGameType_CaptureTheChao:
		strcpy(name, "NetworkCaptureTheChao");
		strcpy(display, "Capture The Chao (Arena)");
		g_RaceApp_GameTypeFlag = 1;
		ForceArenaTrack(name);
		break;
	case NetGameType_BattleArena:
		strcpy(name, "NetworkBattleArena");
		strcpy(display, "Battle Arena (Arena)");
		g_RaceApp_GameTypeFlag = 1;
		ForceArenaTrack(name);
		break;
	case NetGameType_Swag:
		strcpy(name, "NetworkSwag");
		strcpy(display, "Swag (Arena)");
		g_RaceApp_GameTypeFlag = 1;
		ForceArenaTrack(name);
		break;
	case NetGameType_CrazyConga:
		strcpy(name, "NetworkCrazyConga");
		strcpy(display, "Conga (Arena)");
		g_RaceApp_GameTypeFlag = 1;
		ForceArenaTrack(name);
		break;
	case NetGameType_TargetSmash:
		g_RaceApp_TrackIndex = GetIndexForTrack("shinobi");
		strcpy(name, "TargetSmash1Network");
		strcpy(display, "TargetSmash1Network (Track)");
		g_RaceApp_GameTypeFlag = 0;
		break;
	case NetGameType_GateChallenge:
		g_RaceApp_TrackIndex = GetIndexForTrack("shinobi");
		strcpy(name, "GateChallenge1Network");
		strcpy(display, "GateChallenge1Network (Track)");
		g_RaceApp_GameTypeFlag = 0;
		break;
	case NetGameType_Pursuit:
		strcpy(name, "Pursuit");
		strcpy(display, "Pursuit (Track)");
		g_RaceApp_GameTypeFlag = 0;
		break;
	case NetGameType_Barriers:
		g_RaceApp_TrackIndex = GetIndexForTrack("shinobi");
		strcpy(name, "Barriers1Network");
		strcpy(display, "Barriers1Network (Track)");
		g_RaceApp_GameTypeFlag = 0;
		break;
	default:
		sprintf(name, "unknown - type %d", type);
		strcpy(display, name);
		break;
	}
}

RaceApp_FrontEndManager::~RaceApp_FrontEndManager()
{
}

// A pad not yet in the party joins it with the buttons 0x4F0 (the menu gamepads never do). While the panel is open
// (state 1) a member can be picked, then (state 2) back or a yes/no asks to remove that member. Returns whether the
// panel is closed, so the front end may go on; not on the update someone joined or left.

bool RaceApp_FrontEndManager::UpdateParty()
{
	for (unsigned int pad = 0; pad <SlInput::GetNumInputDevices(); ++pad)
	{
		const unsigned int listed = g_pInputDevices != 0 ? static_cast<unsigned int>(g_pInputDevices->size()) : 0;
		SlInputDevice* const device = listed != 0 && pad < listed ? (*g_pInputDevices)[pad] : 0;
		if (device != 0 && _stricmp(device->GetClassName(), "SlGamepadMenu_Platform") != 0 &&
			!PartyManager::IsMemberEnabled(pad) && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & (SlGamepadButton_A | SlGamepadButton_X | SlGamepadButton_Y | SlGamepadButton_B | SlGamepadButton_Start)) != 0)
		{
			PartyManager::AddMember(pad);
			return false;
		}
	}
	if (m_partyState == kParty_Choose)
	{
		const int members = PartyManager::CountMemberNum();
		if (HandleCursorMovement(m_partyCursor, 0, members, true, false, m_partyPad) != 0)
		{
			m_partyConfirm = 0;
			m_partyState = kParty_Confirm;
		}
	}
	else if (m_partyState == kParty_Confirm)
	{
		const unsigned int listed = g_pInputDevices != 0 ? static_cast<unsigned int>(g_pInputDevices->size()) : 0;
		SlInputDevice* const device = listed != 0 && m_partyPad < listed ? (*g_pInputDevices)[m_partyPad] : 0;
		if (device != 0 && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_B) != 0)
		{
			m_partyState = kParty_Choose;
		}
		else if (HandleCursorMovement(m_partyConfirm, 0, 2, true, false, m_partyPad) != 0 && m_partyConfirm == 1)
		{
			PartyManager::RemoveMember(m_partyPad);
			m_partyState = kParty_Idle;
			return false;
		}
	}
	g_RaceApp_NumRacers = PartyManager::CountMemberNum();
	return m_partyState == kParty_Idle;
}

// the value following a key: one word, in the shared buffer
static char* GetParameterValue(const char* found)
{
	static char cWorkingBuffer[0x40];                                       // 0x00BC6DD8
	strncpy(cWorkingBuffer, found, 0x40);
	return strtok(cWorkingBuffer, " \r\n");
}

void RaceApp_FrontEndManager::LoadConfiguredDemo()
{
	const int kCars = 10;
	const unsigned int kGameTypes = 30;
	const unsigned int kDifficulties = 4;

	char path[0x32];
	sprintf_s(path, sizeof(path), "config\\config.txt");
	const ResourceData* const resource = g_pResourceManager->GetResource(SlStringT<char>(path));
	if (!ResourceManager::FileExists(SlStringT<char>(path)))
	{
		return;
	}
	const char* const text = static_cast<const char*>(resource->m_data);
	if (text == 0)
	{
		return;
	}
	const char* found = strstr(text, "TRACK=");
	if (found != 0)
	{
		g_RaceApp_TrackIndex = GetIndexForTrack(GetParameterValue(found + 6));
	}
	g_RaceApp_NumAI = -1;
	for (unsigned int car = 0; car < kCars; ++car)
	{
		char key[0x10];
		sprintf(key, "CAR%d=", car);
		found = strstr(text, key);
		g_RaceApp_Cars[car] = -1;
		if (found != 0)
		{
			++g_RaceApp_NumAI;
			g_RaceApp_Cars[car] = GetIndexForCar(GetParameterValue(found + strlen(key)));
		}
	}
	found = strstr(text, "MODE=");
	if (found != 0)
	{
		const char* const mode = GetParameterValue(found + 5);
		for (unsigned int i = 0; i < kGameTypes; ++i)
		{
			if (strcmp(mode, g_RaceApp_GameTypes[i].m_name) == 0)
			{
				g_RaceApp_GameType = i;
				OnRaceMode_Select(i);
			}
		}
	}
	found = strstr(text, "DIFFICULTY=");
	if (found != 0)
	{
		const char* const difficulty = GetParameterValue(found + 11);
		for (unsigned int i = 0; i < kDifficulties; ++i)
		{
			if (strcmp(difficulty, g_RaceApp_DemoDifficultyNames[i]) == 0)
			{
				g_RaceApp_DemoDifficulty = i;
			}
		}
	}
	found = strstr(text, "WTEVENT=");
	if (found != 0)
	{
		g_RaceApp_WorldTourEvent = atoi(GetParameterValue(found + 8));
		SetupWorldTourEvent(g_RaceApp_WorldTourEvent);
	}
}

// OnTrigger: soft reset polling stops. In the game the menu starts at its event list (the demo one for a playtest
// demo); in the tool the configured track is looked up, the countdown set to 3 seconds and the quick menu shown,
// starting the game unless accept (0x10) is held on the first pad. Either way an empty car or track list gives
// state 0x4B. Without the tuning sheet the fade restarts and pad slots go; the scene root is shown, the main
// window cleared to the clear colour and the front end shown (flags 0..3).
void RaceApp_FrontEndManager::OnTrigger()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->DisablePolling();
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		if (m_carList.size() == 0 || m_trackList.size() == 0)
		{
			m_state = kState_NoLists;
		}
		if (m_playtestDemo == 0)
		{
			g_RaceApp_EventTable = g_RaceApp_Events;
			g_RaceApp_EventCount = 0x1D;
		}
		else
		{
			g_RaceApp_EventTable = g_RaceApp_DemoEvents;
			g_RaceApp_EventCount = g_RaceApp_DemoEventCount;
		}
	}
	else
	{
		if (g_GameConfig.m_pTrack != 0)
		{
			g_RaceApp_TrackIndex = GetIndexForTrack(g_GameConfig.m_pTrack->m_pTrackEntity);
			if (g_RaceApp_TrackIndex == -1)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\RaceAppFrontEnd.cpp", 0x2A1);
				SlDebugPrintf(SlDebugLevel_Warning, "Unknown track name");
				g_RaceApp_TrackIndex = 0;
			}
		}
		m_countdownTime = 3.0f;
		if (m_carList.size() == 0 || m_trackList.size() == 0)
		{
			m_state = kState_NoLists;
		}
		else
		{
			SlInputDevice* const device = SlInput::GetInputDevice(0);
			if (device != 0 &&
				(device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_repeating & SlGamepadButton_A) != 0)
			{
				m_state = kState_MainMenu;
			}
			else
			{
				m_state = kState_RaceStart;
			}
		}
		g_RaceApp_EventTable = g_RaceApp_QuickMenu;
		g_RaceApp_EventCount = 7;
	}
	if (!cFrontEndManager::m_bGoneThroughFrontEnd)
	{
		EmSumoToolNode::ResetFade();
		g_UsePadSlots = 0;
	}
	SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	{
		SeWindowManager::GetDefaultWindow().Get()->m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLACK;
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
}

void RaceApp_FrontEndManager::OnStopTrigger()
{
	SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode()->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
}

// The constructor: no menu, demo or test state, the countdown at three seconds, the lowest
// priority; the leaderboard test's random numbers start from the tick count (never 0).
RaceApp_FrontEndManager::RaceApp_FrontEndManager()
{
	m_state = kState_Idle;
	m_menuCursor = 0;
	m_countdownTime = 3.0f;
	m_unknown124 = 0;
	m_unknown128 = 0;
	m_unknown12C = 0;
	m_onlineState = kNet_Start;
	m_networkLocalPlayer = 0;
	m_partyState = kParty_Idle;
	m_partyCursor = 0;
	m_partyConfirm = 0;
	m_partyPad = 0;
	m_testBoardSize = 0;
	m_testBoard = 0;
	m_testFilter = 0;
	m_testBoardState = 0;
	m_testScore = 0;
	m_playtestDemo = 0;
	m_configuredDemo = 0;
	m_setupSaved = 0;
	m_iPriority = 0xFFFFFF;
	m_mainCursor = 0;
	g_RaceApp_TestRandom.Seed(GetTickCount());
}

SE_RTTI* RaceApp_FrontEndManager::GetSE_RTTI() const
{
	return &RaceApp_FrontEndManager::m_SE_RTTI;
}

SE_RTTI* RaceApp_FrontEndManager::GetSE_RTTIPtr() const
{
	return &RaceApp_FrontEndManager::m_SE_RTTI;
}

SeManagerBase* RaceApp_FrontEndManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int RaceApp_FrontEndManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int RaceApp_FrontEndManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void RaceApp_FrontEndManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The car list: the playtest demo's thirteen characters, else every racer but "(none)"; then
// ordered by name (each entry swapped with every earlier one that comes after it).
void RaceApp_FrontEndManager::PopulateCarList()
{
	if (m_playtestDemo != 0)
	{
		m_carList.push_back(SlStringT<char>("sonic"));
		m_carList.push_back(SlStringT<char>("amy"));
		m_carList.push_back(SlStringT<char>("eggman"));
		m_carList.push_back(SlStringT<char>("tails"));
		m_carList.push_back(SlStringT<char>("gilius"));
		m_carList.push_back(SlStringT<char>("beat"));
		m_carList.push_back(SlStringT<char>("bdjoe"));
		m_carList.push_back(SlStringT<char>("amigo"));
		m_carList.push_back(SlStringT<char>("knuckles"));
		m_carList.push_back(SlStringT<char>("vyse"));
		m_carList.push_back(SlStringT<char>("joemusashi"));
		m_carList.push_back(SlStringT<char>("shadow"));
		m_carList.push_back(SlStringT<char>("aiai"));
	}
	else
	{
		for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
		{
			const RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
			if (racer != 0)
			{
				SlStringT<char> name(racer->m_pName);
				if (!(name == "(none)"))
				{
					m_carList.push_back(name);
				}
			}
		}
	}
	for (unsigned int i = 0; i < m_carList.size(); ++i)
	{
		for (unsigned int j = 0; j < i; ++j)
		{
			if (RaceApp_NameComesAfter(m_carList[j], m_carList[i]) != 0)
			{
				SlStringT<char> swap(m_carList[j]);
				m_carList[j] = m_carList[i];
				m_carList[i] = swap;
			}
		}
	}
}

void RaceApp_FrontEndManager::PopulateTrackList()
{
	if (m_playtestDemo != 0)
	{
		m_trackList.push_back(SlStringT<char>("(none)"));
		m_trackList.push_back(SlStringT<char>("panzerdragoon"));
		m_trackList.push_back(SlStringT<char>("seasidehill2"));
		m_trackList.push_back(SlStringT<char>("goldenaxe"));
		m_trackList.push_back(SlStringT<char>("jetsetradio"));
	}
	else
	{
		for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
		{
			const TrackInfo* const track = GameDatabase::GetTrackFromIndex(i);
			if (track != 0)
			{
				m_trackList.push_back(SlStringT<char>(track->m_pTrackDirectory));
			}
		}
	}
	for (unsigned int i = 0; i < m_trackList.size(); ++i)
	{
		const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[i].GetFilename());
		if (track == 0)
		{
			continue;
		}
		for (unsigned int j = 0; j < i; ++j)
		{
			const TrackInfo* const earlier = GameDatabase::GetTrack(m_trackList[j].GetFilename());
			if (earlier != 0 && RaceApp_NameComesBefore(SlStringT<char>(track->m_pDisplayName), SlStringT<char>(earlier->m_pDisplayName)) != 0)
			{
				SlStringT<char> swap(m_trackList[j]);
				m_trackList[j] = m_trackList[i];
				m_trackList[i] = swap;
			}
		}
	}
}

// "Default" and then each AI game profile by name.
void RaceApp_FrontEndManager::PopulateProfileList()
{
	m_profileList.push_back(SlStringT<char>("Default"));
	for (unsigned int i = 0; i <AIProfileManager::Count(AIProfileManager::ms_pGame); ++i)
	{
		m_profileList.push_back(SlStringT<char>(AIProfileManager::FindByIndex(AIProfileManager::ms_pGame, i)->m_name));
	}
}

// The replays are the .derp files in the data directory's Replays folder.

void RaceApp_FrontEndManager::PopulateReplayList()
{
	SlStringT<char> path(ResourceManager::m_szDataDirectory);
	path += "Replays";
	::std::vector<SlStringT<char> > files;
	SlFile::GetFileNamesInDirectory(&files, path);
	for (::std::vector<SlStringT<char> >::const_iterator file = files.begin(); file != files.end(); ++file)
	{
		const SlStringT<char> entry(file->GetFilename());
		if (entry.FindFirst(".derp") != -1)
		{
			m_replayFiles.push_back(entry);
		}
	}
}

// Starting the race the menus set up: the menu mode of the race types 2-4 settles on 6 (keeping 2
// for type 3), the game config is reset and filled -- in the play-test demo the cars 1-9 drawn at
// random (skipping the first car's), the event (by the menu state: the game type's, the network
// game type's, a loaded replay's or the main menu row's), a net replay recorded when asked
// ("Data\replays\netreplay<n>.derp"), the cars (the network players, the replay's racers, or the
// menu's cars on the pads -- around the device that is the viewport for a private view), the
// track, the copied settings and the AI profiles (the World Tour event's, the track's normal or
// mirrored ones, or the chosen profile's), in a saved set-up the rest of the grid up to MaxPlayers
// (10 by default); then the soft reset is enabled, the game manager and network manager
// triggered, the front end stopped and the menu moved on (0x2A online, else 7 unless a demo).
void RaceApp_FrontEndManager::UpdateMenu_StartGame()
{
	if (g_RaceApp_GameType == kGameType_BattleArena || g_RaceApp_GameType == kGameType_BattleRace || g_RaceApp_GameType == kGameType_CaptureTheChao)
	{
		const int mode = g_RaceApp_MenuMode;
		if (mode == eFrontEndMode_None || mode == eFrontEndMode_SingleRace || mode == eFrontEndMode_GrandPrix || mode == eFrontEndMode_TimeAttack || mode == eFrontEndMode_Unknown7)
		{
			g_RaceApp_MenuMode = eFrontEndMode_PartyPlay;
		}
		else if (mode == eFrontEndMode_WorldTour)
		{
			if (g_RaceApp_GameType != kGameType_BattleRace)
			{
				g_RaceApp_MenuMode = eFrontEndMode_PartyPlay;
			}
		}
		else if (mode == eFrontEndMode_Unknown8 || mode == eFrontEndMode_Unknown9)
		{
			g_RaceApp_MenuMode = eFrontEndMode_PartyPlay;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = g_RaceApp_MenuMode;
	SeManagerBase* const gameManager = SeApp::ms_pSingleton->FindManager("GameManager");
	if (gameManager == 0)
	{
		return;
	}
	SlStringT<char> eventName("");
	g_GameConfig.Reset();
	if (m_playtestDemo != 0)
	{
		unsigned int random = RandGame.genrand_u32();
		unsigned int car = random % m_carList.size();
		for (int i = 1; i < 10; ++i)
		{
			if (GetIndexForCar(m_carList[car].AsChar()) == g_RaceApp_Cars[0])
			{
				car = (car + 1) % m_carList.size();
			}
			g_RaceApp_Cars[i] = GetIndexForCar(m_carList[car].AsChar());
			car = (car + 1) % m_carList.size();
		}
	}
	char name[64];
	char display[64];
	if (m_state == kState_StartGame)
	{
		GetGameTypeName(g_RaceApp_GameType, name);
		eventName = name;
		if (g_RaceApp_GameTypeFlag != 0)
		{
			ForceArenaTrack(name);
		}
	}
	else if (m_state == kState_NetRaceStart)
	{
		const unsigned int type = Network_GetGameType();
		if (type != NetGameType_None)
		{
			GetNetworkTypeName(type, name, display);
			eventName = name;
			if (g_RaceApp_GameTypeFlag != 0)
			{
				ForceArenaTrack(name);
			}
		}
	}
	else if (m_state == kState_ReplayStart)
	{
		RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
		if (replay != 0)
		{
			if (!replay->IsLoaded())
			{
				return;
			}
			g_RaceApp_RaceOption = 0;
			g_GameConfig.SetReplayMode(EReplayMode_Playing);
			g_GameConfig.SetEventInfo(replay->m_event);
		}
	}
	else
	{
		eventName = g_RaceApp_EventTable[m_mainCursor].m_pPrefix;
	}

	if (m_state != kState_ReplayStart)
	{
		g_GameConfig.SetEventInfo(eventName);
	}
	if (g_RaceApp_RaceOption != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->CreateNetReplay();
		RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
		if (replay != 0)
		{
			SlStringT<char> path;
			path.Sprintf("Data\\replays\\netreplay%d.derp", m_replayFiles.size());
			replay->CreateReplay(SlStringT<char>(path));
			g_GameConfig.SetReplayMode(EReplayMode_Recording);
		}
	}

	if (m_state == kState_NetRaceStart)
	{
		for (unsigned int i = 0; static_cast<int>(i) < Network_GetNumPlayers(); ++i)
		{
			int pad = -1;
			if (Network_IsPlayerLocal(i))
			{
				pad = Network_GetLocalPadIndex(i);
			}
			const unsigned int character = Network_GetCharacter(i);
			int control;
			if (Network_IsPlayerAI(i))
			{
				control = 7;
			}
			else
			{
				control = 8;
				if (pad >= 0)
				{
					control = pad;
				}
			}
			const RacerInfo* const racer = GameDatabase::GetRacerFromNetworkID(character);
			if (racer != 0)
			{
				g_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(control), 0);
			}
		}
	}
	else if (m_state == kState_ReplayStart)
	{
		RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
		if (replay != 0)
		{
			g_RaceApp_NumAI = 0;
			for (unsigned int i = 0; i < replay->m_numRacers; ++i)
			{
				g_GameConfig.AddCar(replay->m_characters[i], EControlType_Remote, 0);
			}
		}
	}
	else if (g_RaceApp_AllAI == 0)
	{
		int viewport = -1;
		for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
		{
			if (static_cast<SlGamepad*>(SlInput::GetInputDevice(i))->IsViewport() != 0)
			{
				viewport = static_cast<int>(i);
			}
		}
		if (g_RaceApp_SplitScreenFpsTest != 0)
		{
			viewport = 0;
			g_RaceApp_PrivateView = 0;
		}
		g_GameConfig.m_secondaryScreenUser = g_RaceApp_PrivateView;
		if (viewport >= 0 && g_RaceApp_PrivateView >= 0)
		{
			int next = 0;
			for (int i = 0; i < g_RaceApp_NumRacers; ++i)
			{
				if (next == viewport)
				{
					++next;
				}
				if (g_RaceApp_Cars[i] < static_cast<int>(m_carList.size()))
				{
					int control;
					if (i == g_RaceApp_PrivateView)
					{
						control = viewport;
					}
					else
					{
						control = next++;
					}
					const unsigned int isPlayerRacer = i == g_RaceApp_PlayerRacer;
					g_GameConfig.AddCar(SlStringT<char>(m_carList[g_RaceApp_Cars[i]].GetFilename()),
						static_cast<EControlTypes>(control), isPlayerRacer);
				}
			}
		}
		else
		{
			for (int i = 0; i < g_RaceApp_NumRacers; ++i)
			{
				const int car = g_RaceApp_Cars[i];
				if (car >= 0 && static_cast<unsigned int>(car) < m_carList.size())
				{
					const unsigned int isPlayerRacer = i == g_RaceApp_PlayerRacer;
					if (g_RaceApp_NumRacers == 1)
					{
						g_GameConfig.AddCar(SlStringT<char>(m_carList[car].GetFilename()),
							static_cast<EControlTypes>(g_RaceApp_SelectingPad), isPlayerRacer);
					}
					else
					{
						g_GameConfig.AddCar(SlStringT<char>(m_carList[car].GetFilename()),
							static_cast<EControlTypes>(i), isPlayerRacer);
					}
				}
			}
		}
	}

	::std::vector<SlStringT<char> > grid;
	if (m_state == kState_ReplayStart)
	{
		RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
		if (replay != 0)
		{
			g_GameConfig.AddTrack(replay->m_track, false);
		}
	}
	else if (GameManager::IsGameTournament() != 0)
	{
		g_RaceApp_TrackIndex = g_GameConfig.m_pEvent->m_tracks[0];
		g_GameConfig.AddTrack(static_cast<unsigned int>(g_RaceApp_TrackIndex), false);
	}
	else if (g_RaceApp_TrackIndex < static_cast<int>(m_trackList.size()))
	{
		g_GameConfig.AddTrack(SlStringT<char>(m_trackList[g_RaceApp_TrackIndex].GetFilename()), false);
	}
	g_GameConfig.m_limit = g_RaceApp_NumAI;
	g_GameConfig.m_difficulty = g_RaceApp_DemoDifficulty;
	g_GameConfig.m_forceSplitScreenFiles = g_RaceApp_SplitScreenTracks;
	g_GameConfig.m_mirrored = g_RaceApp_Mirrored;
	g_GameConfig.m_splitScreenRender = g_RaceApp_SplitScreenFpsTest;
	g_GameConfig.m_numLapsOverride = g_RaceApp_NumLaps;
	g_GameConfig.m_aiDifficulty = g_RaceApp_Difficulty;
	if (m_uSelectedGameProfile == 0)
	{
		if (g_RaceApp_Difficulty <= 3)
		{
			g_GameConfig.m_difficulty = g_RaceApp_Difficulty;
			if (g_RaceApp_TrackIndex > 0 && static_cast<unsigned int>(g_RaceApp_TrackIndex) < GameDatabase::m_uNumTracks)
			{
				if (m_state == kState_StartGame)
				{
					if (g_RaceApp_WorldTourEvent != -1)
					{
						const WTEventInfo& event = GameDatabase::m_pWTEventsInfo[g_RaceApp_WorldTourEvent];
						g_GameConfig.m_games[0] = event.m_aIProfileClassC;
						g_GameConfig.m_games[1] = event.m_aIProfileClassB;
						g_GameConfig.m_games[2] = event.m_aIProfileClassA;
						g_GameConfig.m_games[3] = event.m_aIProfileClassAllStar;
						g_GameConfig.m_useTrackGames = 0;
					}
				}
				else
				{
					const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[g_RaceApp_TrackIndex].GetFilename());
					const bool mirrored = g_RaceApp_Mirrored != 0;
					g_GameConfig.m_games[0] = mirrored ? track->m_defaultMirrorClassCProfile : track->m_defaultClassCProfile;
					g_GameConfig.m_games[1] = mirrored ? track->m_defaultMirrorClassBProfile : track->m_defaultClassBProfile;
					g_GameConfig.m_games[2] = mirrored ? track->m_defaultMirrorClassAProfile : track->m_defaultClassAProfile;
					g_GameConfig.m_games[3] = mirrored ? track->m_defaultMirrorClassASProfile : track->m_defaultClassASProfile;
					g_GameConfig.m_useTrackGames = 1;
				}
			}
		}
	}
	else
	{
		g_GameConfig.m_game = AIProfileManager::FindByIndex(AIProfileManager::ms_pGame, m_uSelectedGameProfile - 1)->m_hash;
		g_GameConfig.m_useTrackGames = 0;
	}
	if (g_RaceApp_GameTypeFlag == 0 && m_setupSaved != 0)
	{
		unsigned int maxPlayers = 10;
		const SeAppCmdLineArg* const arg = SeApp::ms_pSingleton->FindCommandLineArg("MaxPlayers");
		if (arg != 0)
		{
			maxPlayers = SumoPlatform_ParseInt(arg->GetValue(0).AsChar());
		}
		for (unsigned int i = g_RaceApp_NumRacers; i < maxPlayers; ++i)
		{
			if (g_RaceApp_Cars[i] < 0 || g_RaceApp_Cars[i] > static_cast<int>(m_carList.size()))
			{
				g_RaceApp_Cars[i] = 0;
			}
			grid.push_back(SlStringT<char>(m_carList[g_RaceApp_Cars[i]].GetFilename()));
		}
		g_GameConfig.CompleteGrid(grid);
	}
	SoftResetManager::ms_pSE_RTTI_SINGLETON->EnableSystem();
	gameManager->OnTrigger();
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
	OnStopTrigger();
	if (Network_IsNetworkGame())
	{
		m_state = kState_NetLobby;
		m_onlineState = kNet_Voting;
	}
	else if (m_configuredDemo == 0)
	{
		m_state = kState_MainMenu;
	}
}

void RaceApp_FrontEndManager::OnInitialiseCompleted()
{
	PopulateCarList();
	PopulateTrackList();
	PopulateReplayList();
	g_RaceApp_TrackIndex = GetIndexForTrack("panzerdragoon");
	if (g_RaceApp_TrackIndex == -1)
	{
		g_RaceApp_TrackIndex = 0;
	}
	const char* last;
	if (SeApp::ms_pSingleton->FindCommandLineArg("OneCharacter") == 0)
	{
		g_RaceApp_Cars[0] = GetIndexForCar("dragon");
		g_RaceApp_Cars[1] = GetIndexForCar("knuckles");
		g_RaceApp_Cars[2] = GetIndexForCar("amy");
		g_RaceApp_Cars[3] = GetIndexForCar("beat");
		g_RaceApp_Cars[4] = GetIndexForCar("tails");
		g_RaceApp_Cars[5] = GetIndexForCar("sonic");
		g_RaceApp_Cars[6] = GetIndexForCar("aiai");
		g_RaceApp_Cars[7] = GetIndexForCar("bdjoe");
		g_RaceApp_Cars[8] = GetIndexForCar("vyse");
		last = "shadow";
	}
	else
	{
		g_RaceApp_Cars[0] = GetIndexForCar("tails");
		g_RaceApp_Cars[1] = GetIndexForCar("tails");
		g_RaceApp_Cars[2] = GetIndexForCar("tails");
		g_RaceApp_Cars[3] = GetIndexForCar("tails");
		g_RaceApp_Cars[4] = GetIndexForCar("tails");
		g_RaceApp_Cars[5] = GetIndexForCar("tails");
		g_RaceApp_Cars[6] = GetIndexForCar("tails");
		g_RaceApp_Cars[7] = GetIndexForCar("tails");
		g_RaceApp_Cars[8] = GetIndexForCar("tails");
		last = "tails";
	}
	g_RaceApp_Cars[9] = GetIndexForCar(last);
	if (m_playtestDemo != 0)
	{
		g_RaceApp_GameType = kGameType_SingleRace;
	}
	g_RaceApp_MenuStep = 0;
	OnRaceMode_Select(g_RaceApp_GameType);
	GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
	if (game != 0)
	{
		g_RaceApp_Difficulty = g_GameConfig.m_aiDifficulty;
		g_RaceApp_Mirrored = g_GameConfig.m_mirrored != 0;
		g_RaceApp_DemoDifficulty = g_GameConfig.m_difficulty;
		const SeAppCmdLineArg* arg = SeApp::ms_pSingleton->FindCommandLineArg("Track");
		if (arg != 0)
		{
			const int track = GetIndexForTrack(arg->GetValue(0).AsChar());
			if (track != -1)
			{
				g_RaceApp_TrackIndex = track;
				g_RaceApp_SavedTrackIndex = track;
			}
		}
		arg = SeApp::ms_pSingleton->FindCommandLineArg("Car");
		if (arg != 0)
		{
			const int car = GetIndexForCar(arg->GetValue(0).AsChar());
			if (car != -1)
			{
				g_RaceApp_Cars[0] = car;
				g_RaceApp_SavedCars[0] = car;
			}
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("AudioMenu") != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->m_audioDebug = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("PlaytestDemo") != 0)
		{
			m_playtestDemo = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("NoAIEngines") != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->m_online = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("NoAudio") != 0)
		{
			SlAudio_Wwise::ms_DisableAudio = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("fmvcapture") != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("SplitScreenFpsTest") != 0)
		{
			g_RaceApp_SplitScreenFpsTest = 1;
		}
		if (SeApp::ms_pSingleton->FindCommandLineArg("SplitScreenTracks") != 0)
		{
			g_RaceApp_SplitScreenTracks = 1;
		}
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		SeWindowManager::GetDefaultWindow().Get()->m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLACK;
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noControllerScreen == 0)
	{
		unsigned int pad = 0;
		if (SeApp::ms_pSingleton->FindCommandLineArg("touch") != 0 || SeApp::ms_pSingleton->FindCommandLineArg("tilt") != 0)
		{
			if (SlInput::GetNumInputDevices() != 0)
			{
				unsigned int i = 0;
				do
				{
					const SlGamepad* const device = static_cast<const SlGamepad*>(SlInput::GetInputDevice(i));
					pad = i;
					if (device->m_touchConnected != 0)
					{
						break;
					}
					++i;
				} while (i <SlInput::GetNumInputDevices());
			}
		}
		PartyManager::Initialise(pad, 0);
	}
	if (m_playtestDemo == 0)
	{
		g_RaceApp_EventTable = g_RaceApp_Events;
		g_RaceApp_EventCount = 0x1D;
	}
	else
	{
		g_RaceApp_EventTable = g_RaceApp_DemoEvents;
		g_RaceApp_EventCount = g_RaceApp_DemoEventCount;
	}
	if (m_configuredDemo != 0)
	{
		SetSoundEffectsVolume(0.0f);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_SFX").AsChar(), 0.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Music").AsChar(), 0.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Announcer").AsChar(), 0.0f, 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Audience").AsChar(), 0.0f, 0xFFFFFFFF);
		LoadConfiguredDemo();
	}
}

// OnUpdate: nothing while the party is initialised and its update says so; otherwise the front
// end's state runs. State 1 waits for the file system, the game database (loading step 4) and the
// game manager's preload: then the front end is initialised, the profiles listed, shown (flags
// 0xE; hidden in tool mode) and the next state picked (0x13 or 0x14 by whether the front end was
// triggered, 7 for the demo, 0x12 for the model viewer, 10 for a configured demo); any but 0x13
// and 0x14 first loads the resident data (states 4, 5). The menu states run their menus; 0x12 and
// 0x13 trigger the model viewer's or the front end's manager and stop this one.
void RaceApp_FrontEndManager::OnUpdate()
{
	GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
	if (PartyManager::IsInitialised() && !UpdateParty())
	{
		return;
	}
	switch (m_state)
	{
	case kState_WaitDatabase:
		if (SlFile_IsReady() && GameDatabase::m_CurrentState == GameDatabase::kLoadState_Loaded && GameManager::ms_pSE_RTTI_SINGLETON->IsPreLoadComplete() != 0)
		{
			OnInitialiseCompleted();
			PopulateProfileList();
			if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
			{
				ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
			}
			else
			{
				ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
			}
			m_state = g_RaceApp_FrontEndTriggered == 0 ? 0x14 : 0x13;
			if (game != 0)
			{
				if (game->m_demoByFrontEndState != 0)
				{
					m_state = kState_MainMenu;
				}
				if (game->m_startModelViewer != 0)
				{
					m_state = kState_AnimViewer;
				}
			}
			if (game->m_carListFiltered != 0)
			{
				m_state = kState_AnimViewer;
			}
			if (m_configuredDemo != 0)
			{
				m_state = kState_StartGame;
			}
			if (m_state != kState_FrontEnd && m_state != kState_NoDemo)
			{
				m_stateAfterLoad = m_state;
				m_state = kState_WaitPreLoad;
			}
		}
		break;
	case kState_WaitPreLoad:
		if (GameManager::ms_pSE_RTTI_SINGLETON->IsPreLoadComplete() != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->StartLoadResidentData();
			m_state = kState_WaitResidentData;
		}
		break;
	case kState_WaitResidentData:
		if (GameManager::ms_pSE_RTTI_SINGLETON->IsResidentDataLoaded())
		{
			m_state = m_stateAfterLoad;
		}
		break;
	case kState_StartGameCountdown:
		UpdateMenu_StartGameCountdown();
		break;
	case kState_MainMenu:
		UpdateMenu_Main();
		break;
	case kState_RaceSetup:
		UpdateMenu_RaceSetup();
		break;
	case kState_Cheats:
		UpdateMenu_Cheats();
		break;
	case kState_SelectSpecificPlayer:
		UpdateMenu_SelectSpecificPlayer();
		break;
	case kState_SelectCar:
	case kState_NetSelectCar:
		UpdateMenu_SelectCar();
		break;
	case kState_SelectTrack:
	case kState_NetSelectTrack:
		UpdateMenu_SelectTrack();
		break;
	case kState_SelectGameProfile:
		UpdateMenu_SelectGameProfile();
		break;
	case kState_SelectReplay:
		UpdateMenu_SelectReplay();
		break;
	case kState_TestSaveLoad:
		UpdateMenu_TestSaveLoad();
		break;
	case kState_GameMode:
	case kState_StartGame:
	case kState_RaceStart:
	case kState_NetRaceStart:
	case kState_ReplayStart:
		UpdateMenu_StartGame();
		break;
	case kState_AnimViewer:
		if (ModelViewer_FrontEndManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			ModelViewer_FrontEndManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
			OnStopTrigger();
		}
		break;
	case kState_CreateNetwork:
	case kState_JoinNetwork:
	case kState_SearchNetwork:
	case kState_NetLobby:
		UpdateMenu_NetGame();
		break;
	case kState_Leaderboards:
		UpdateMenu_TestLeaderboards();
		break;
	case kState_FrontEnd:
		if (FrontEndManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			g_RaceApp_FrontEndTriggered = 1;
			FrontEndManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
			OnStopTrigger();
		}
		break;
	case kState_NoDemo:
	case kState_Demo:
	case kState_AssetViewer:
		TriggerFrontEnd();
		break;
	}
}

// the shared OnGameStart of the managers that only run the manager base's
SeOnGameResult RaceApp_FrontEndManager::OnGameStart(unsigned int flags)
{
	return SeManagerBase::OnGameStart(flags);
}

void RaceApp_FrontEndManager::OnClose()
{
}

void RaceApp_FrontEndManager::OnRender()
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void RaceApp_FrontEndManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

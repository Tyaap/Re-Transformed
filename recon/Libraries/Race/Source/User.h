#pragma once
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "SlMaths/Common/SlQuickRand32.h"
class UserControlOptions
{
public:
	// Guessed: the prefix (the names follow the HIGH / MIDDLE / LOW pointer animations)
	// m_altControl, GetActiveAltControl: the pad, tilt or touch (the "tilt" / "touch" command line arguments).
	// Guessed: Pad.
	enum
	{
		kAltControl_Pad = 0,
		kAltControl_Tilt = 1,
		kAltControl_Touch = 2
	};

	enum
	{
		kButtonPosition_High = 0,
		kButtonPosition_Middle = 1,
		kButtonPosition_Low = 2
	};
	int GetActiveAltControl();  // 0x006D3AA0

	int m_invertStunts; // +0x0
	int m_invertFlight; // +0x4
	int m_rumble; // +0x8
	int m_tiltOn; // +0xC
	int m_flightAssist; // +0x10
	int m_advanced; // +0x14
	int m_pilotAid; // +0x18
	int m_altControl; // +0x1C
	int m_buttonPosition; // +0x20
};

#include "Experience.h"
#include "Progress.h"

class Racer;

// Guessed: the names (behaviour). The step of the active tutorial tip in m_tutorialState; no code stores or tests 3.
enum UserTutorialState
{
	UserTutorialState_None = 0,
	UserTutorialState_Waiting = 1,  // activated; its tip shows once the interface resources are loaded
	UserTutorialState_Shown = 2,  // the tip is up
	UserTutorialState_Passed = 4,  // the pass count down runs
	UserTutorialState_Removed = 5,  // hidden; DestroyTutIcon unloads the resources
	UserTutorialState_RemoveWhenLoaded = 6,  // hidden while they were loading
};

// Guessed: the type name and the TUTORIAL_ prefix; the rest follows the tutorial's row of User::m_TutorialFileNames
// (User.cpp: its icon and screen names; the second HOT_LAP_WT row gets _2).
enum UserTutorial
{
	TUTORIAL_ACCELERATING = 0,
	TUTORIAL_PICK_UPS = 1,
	TUTORIAL_DRIFTING = 2,
	TUTORIAL_DRIFT_BOOST_1 = 3,
	TUTORIAL_BOOST = 4,
	TUTORIAL_HOT_ROD = 5,
	TUTORIAL_ICE_CANNON = 6,
	TUTORIAL_RC_CAR = 7,
	TUTORIAL_TWISTER = 8,
	TUTORIAL_SWARM = 9,
	TUTORIAL_GLOVE = 10,
	TUTORIAL_BLOWFISH = 11,
	TUTORIAL_FIREWORK = 12,
	TUTORIAL_BLOCKING = 13,
	TUTORIAL_STUNTS_LAND = 14,
	TUTORIAL_DRIFT_CHALLENGE_101 = 15,
	TUTORIAL_TRAFFIC_ATTACK_101 = 16,
	TUTORIAL_TRAFFIC_ATTACK_LINKS = 17,
	TUTORIAL_BOOST_CHALLENGE_101 = 18,
	TUTORIAL_PURSUIT_101 = 19,
	TUTORIAL_VERSUS_101 = 20,
	TUTORIAL_VERSUS_BEAT_PLAYER = 21,
	TUTORIAL_CAPTURE_THE_CHAO_101 = 22,
	TUTORIAL_CAPTURE_THE_CHAO_RETURN = 23,
	TUTORIAL_BATTLE_101 = 24,
	TUTORIAL_BATTLE_GHOST = 25,
	TUTORIAL_HOT_LAP_WT = 26,
	TUTORIAL_BATTLE_RACE = 27,
	TUTORIAL_NEAR_MISS_BOOST = 28,
	TUTORIAL_TEAM_WEAPON_SLOT = 29,
	TUTORIAL_HOT_LAP_WT_2 = 30,
	TUTORIAL_EVASION_AIR = 31,
};

class User
{
public:
	// m_fruitMachineMode: the eFrontEndMode a fruit machine prize was won in; this matches no mode (Guessed: the name)
	enum
	{
		kFruitMachineMode_None = 10
	};
	// Guessed: the names. m_fruitMachine (GetFruitMachineType): none, a challenge, a gift (after the front end's
	// chance of challenge / of gift).
	enum
	{
		kFruitMachine_None = 0,
		kFruitMachine_Challenge = 1,
		kFruitMachine_Gift = 2
	};

	void ForceFruitMachineGift(Racer* racer, int item);  // 0x006D3090
	int GetFruitMachineChallenge() const;  // 0x0088D6B0
	void AddFinishPosition(unsigned char position, unsigned char count);  // 0x006D2E00
	Racer* FindMyRacer();  // 0x006D30C0
	void SetPlayedFlag(unsigned char bit);  // 0x006D3110
	void ClearMatchmakingPlayedFlags();  // 0x006D3140
	unsigned char GetMatchmakingPlayedFlag() const;  // 0x006D3160
	int HasPassedTutorial(unsigned char tutorial);  // 0x006D31B0
	unsigned int GetTutorialIcon();  // 0x006D31F0
	unsigned int GetTutorialTick();  // 0x006D3250
	void ShowTutIcon();  // 0x006D32B0
	void HideTutIcon();  // 0x006D3360
	void DestroyTutIcon();  // 0x006D33A0
	void SetCompletedSecondaryGoal(int success);  // 0x006D3410
	void Initialise(unsigned int stats);  // 0x006D3420
	void SetTutorialState(int tutorial, unsigned int passed);  // 0x006D3620
	void DeactivateTutorial(int tutorial, float time);  // 0x006D3700
	void UpdateTutorials();  // 0x006D3790
	void Update();  // 0x006D3B20
	int GetFruitMachineType();  // 0x006D3B60
	int ActivateTutorial(int tutorial, float time, unsigned int flags);  // 0x006D3E70
	User();  // 0x006D4070
	~User();  // 0x006D4140
	void UpdateProgressionAwards();  // 0x006D41A0

	unsigned int m_device; // +0x0
	UserControlOptions m_controlOptions; // +0x4
	int m_fruitMachineMode; // +0x28
	Experience m_experience; // +0x2C
	int m_unknown650; // +0x650
	unsigned int m_fruitMachine; // +0x654
	int m_fruitMachineItem; // +0x658
	int m_fruitMachineChallenge; // +0x65C
	int m_fruitMachineIndex; // +0x660
	Progress m_progress; // +0x664
	StatManager m_stats; // +0xA38
	char m_unknownA50[0x10];
	union { unsigned __int64 m_progressFlags; unsigned int m_progressWords[2]; }; // +0xA60
	char m_unknownA68[0x20];
	float m_tutorialTime; // +0xA88
	float m_tutorialPassTime; // +0xA8C
	float m_tutorialCooldown; // +0xA90
	unsigned int m_tutorialFlags; // +0xA94
	int m_completedSecondaryGoal; // +0xA98
	int m_retryEvent; // +0xA9C
	unsigned int m_retryCount; // +0xAA0
	int m_tutorialIndex; // +0xAA4
	int m_tutorialsEnabled; // +0xAA8
	unsigned int m_tutorialReset; // +0xAAC
	unsigned int m_tutorialScene; // +0xAB0
	UserTutorialState m_tutorialState; // +0xAB4
	unsigned long m_tutorialSound; // +0xAB8
	SlQuickRand32 m_random; // +0xABC
	unsigned char m_ratedGames; // +0xAC0
	signed char m_weightedRating; // +0xAC1
	signed char m_rating; // +0xAC2
	char m_tutorialShown; // +0xAC3
	unsigned char m_unknownAC4; // +0xAC4
	int m_novicePilot; // +0xAC8
	int m_allStarPoints; // +0xACC
	static const char m_TutorialFileNames[32][32];  // 0x00A03E30
};

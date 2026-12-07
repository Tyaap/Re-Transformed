#pragma once
#include "string.h"
#include "Libraries/Race/Source/StaticQueue.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/StateBase.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

class CSceneHelper;
class CSizedStringGen;

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowRewardEarned : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    // Nested type written by hand (Libraries/Race/Source/GameState_ShowRewardEarned_stXPGrow.inl):
    // One XP award shown on a player's bar (the original's symbols: GameState_ShowRewardEarned::stXPGrow, queued by
    // StaticQueue<stXPGrow, 32>): the goal string (and its argument), the XP target, the XP counted so far,
    // a timer and how long the item shows, whether it counts XP up, and a text prefix for the target.
    // Not verified against the running game. Member names are descriptive.
    class stXPGrow
    {
    public:
    	stXPGrow()
    		: m_uGoalString(0), m_uArgument(0), m_uTarget(0xFFFFFFFF), m_fCounted(0.0f), m_fTimer(0.0f), m_fDuration(0.0f),
    		m_bCounts(1)
    	{
    		strcpy_s(m_szPrefix, sizeof(m_szPrefix), "");
    	}

    	// the word StaticQueue<stXPGrow, 32> fills its items with when it clears them (0x0081F510)
    	friend int StaticQueueFill(const stXPGrow& empty)
    	{
    		return static_cast<int>(empty.m_uTarget);
    	}

    	unsigned int m_uGoalString;  // +0x00 string id
    	unsigned int m_uArgument;    // +0x04 the goal string's argument (0: none)
    	unsigned int m_uTarget;      // +0x08 XP
    	float m_fCounted;            // +0x0C XP counted so far
    	float m_fTimer;              // +0x10
    	float m_fDuration;           // +0x14
    	int m_bCounts;               // +0x18 counts XP up (else shows for its duration)
    	char m_szPrefix[0x10];       // +0x1C
    };

    // Nested type written by hand (Libraries/Race/Source/GameState_ShowRewardEarned_PlayerGrowXP.inl):
    // A player's XP panel on the post race reward screen (the original's symbols:
    // GameState_ShowRewardEarned::PlayerGrowXP); the screen holds five. Its queue holds the awards the
    // bar counts up (stXPGrow, nested in the screen before this one).
    // Not verified against the running game. Member names are descriptive.
    class PlayerGrowXP
    {
    public:
    	PlayerGrowXP();                                                    // 0x0081FB40
    	~PlayerGrowXP();                                                   // 0x0081F4B0
    	void DeleteStringGen();                                            // 0x0081F010
    	void CreateStringGen();                                            // 0x0081F070
    	void RegisterItem(unsigned int goalString, unsigned int argument, unsigned int target, const char* prefix,
    		float duration, int counts);                     // 0x0081FA50
    	void UpdateElements();                                             // 0x0081FC10
    	void PlayPointsSound();                                            // 0x00820370
    	void SetXPString();                                                // 0x00820440
    	void SkipToEnd();                                                  // 0x008205E0
    	void InitElements();                                               // 0x00820740
    	void LevelUp();                                                    // 0x008209D0
    	void Init(unsigned int player, unsigned int racer, CSceneHelper* scene);  // 0x00820A90
    	void UpdateValues(float elapsed);                                  // 0x00820C70
    	void Update(float elapsed);                                        // 0x00820F20
    	void StopPointsSound();                                            // 0x0081EFE0

    	StaticQueue<stXPGrow, 32> m_tItems;                 // +0x000
    	enum { kText_Name, kText_CurrentLevel, kText_NextLevel, kText_Score, kText_Target, kNumTexts };
    	CSizedStringGen* m_pTexts[kNumTexts];             // +0x5BC (an array: the create / delete loops index it)
    	GameEffectParticleSystem m_tLevelUpEffect;        // +0x5D0
    	int m_iRacer;                                       // +0x6B0
    	int m_iPlayer;                                      // +0x6B4
    	float m_fXP;                                        // +0x6B8 within the level
    	float m_fXPNeeded;                                  // +0x6BC for the level
    	unsigned int m_uLevel;                              // +0x6C0
    	CSceneHelper* m_pScene;                           // +0x6C4
    	int m_bLevellingUp;                                 // +0x6C8
    	int m_bFinishing;                                   // +0x6CC
    	int m_bFinished;                                    // +0x6D0
    	int m_bSkipped;                                     // +0x6D4
    	unsigned int m_uAnimHash;                           // +0x6D8 the object whose animation is awaited
    	unsigned int m_uPointsSound;                        // +0x6DC
    };

    virtual void OnLoadResources() override; // 0x0081F630
    virtual void OnEnter() override; // 0x0081F1C0
    virtual void OnUpdate() override; // 0x00820F60
    virtual void OnExit() override; // 0x0081F7F0

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    GameState_ShowRewardEarned() {}  // 0x00704870

    int m_iState; // +0x18
    StateTimer m_tTimer; // +0x1C
    int m_aiRacers[5]; // +0x28
    char m_unknown3C[0x34];
    PlayerGrowXP m_aPlayers[5]; // +0x70
    int m_iPlayerCount; // +0x22D0
    int m_iModPlayer; // +0x22D4
    int m_iStars; // +0x22D8
    int m_iPreviousMedal; // +0x22DC
    unsigned int m_uFocus; // +0x22E0
    int m_firstPage; // +0x22E4
    int m_pageCount; // +0x22E8
    CSizedStringGen * m_apTexts[17]; // +0x22EC
    int m_bSoundPlayed; // +0x2330
    int m_selection; // +0x2334
    int m_bSkipping; // +0x2338
    int m_bMedalImproved; // +0x233C
    int m_bTouchSkip; // +0x2340
    char m_unknown2344[0xC]; // up to the class size 0x2350
};

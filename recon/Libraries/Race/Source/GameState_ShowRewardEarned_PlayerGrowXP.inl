class CSceneHelper;
class CSizedStringGen;
class GameEffectParticleSystem;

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

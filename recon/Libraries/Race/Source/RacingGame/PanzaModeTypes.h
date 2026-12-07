#pragma once
// Hand-written (docs/Overrides.csv: include;Race_GameTypePanza;PanzaModeTypes.h): the records of the Panza
// mode (Race_GameTypePanza) that have no class of their own. Known (PC): the offsets and
// sizes from the mode's functions - the 64 popups (AddPopupScore, UpdatePopupScores, the constructor), the
// 12 enemy types (CreateEnemyFromDataBase, Panza_WaveObject::OnCreate) and the 8 players (ResetPanzas,
// CalculateBonusScore, PlayerAddScore, RacerHitCollision).
// Guessed: the struct and member names (the original build names the popup class PopupScore; the enemy
// columns follow the "<enemy>_<field>" cells of the spreadsheet). Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

// the pop-up table of the Panza and mechanic all-star modes
const unsigned int kNumPopups = 64;

// a score shown where it was won: two seconds (its time runs down to zero)
class PopupScore
{
public:
	PopupScore() : m_score(0), m_time(0.0f) {}

	unsigned int m_score;                       // +0x00
	float m_time;                               // +0x04 shown while above zero
	char m_unknown8[0x8];                      // +0x08 not known
	SlSimdMath::SlVector4 m_position;        // +0x10
};

// one enemy type read from the spreadsheet: one column per difficulty
struct Panza_EnemySettings
{
	enum { kNumColumns = 5 };

	unsigned char m_used;                       // +0x00 filled from the sheet (the first only)
	char m_pad01[0x3];
	float m_fireDelay[kNumColumns];             // +0x04
	float m_fireRate[kNumColumns];              // +0x18
	int m_fireCount[kNumColumns];               // +0x2C
	float m_burstRate[kNumColumns];             // +0x40
	int m_burstCount[kNumColumns];              // +0x54
	int m_homing[kNumColumns];                  // +0x68 projectile
	float m_speed[kNumColumns];                 // +0x7C projectile
	float m_turnSpeed[kNumColumns];             // +0x90 projectile
	float m_acceleration[kNumColumns];          // +0xA4 projectile
	float m_lifespan[kNumColumns];              // +0xB8 projectile
	int m_damage[kNumColumns];                  // +0xCC projectile
	int m_lives[kNumColumns];                   // +0xE0
	int m_score[kNumColumns];                   // +0xF4
};

// a player's score in the mode
struct Panza_PlayerScore
{
	int m_score;                                // +0x00
	int m_combo;                                // +0x04 scores within two seconds of each other
	int m_comboCount;                            // +0x08 cleared on reset
	float m_lastScoreTime;                      // +0x0C the race time of the last score
	int m_bonusScore;                            // +0x10 cleared on reset
	int m_health;                               // +0x14 the mode's starting health on reset
};

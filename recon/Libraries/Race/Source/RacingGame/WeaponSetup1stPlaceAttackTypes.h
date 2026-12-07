// The first place attack's per-surface setup (Land, Water, Air) as WeaponSetup_1stPlaceAttack::Serialise saves it
// ("<Surface>_<Name>"), and the drop pattern grid its mines are placed on.
#pragma once

class Racer;
class TriggerPhantomCollisionListener;

// one row of mines
struct WeaponSetup1stPlaceAttackRow
{
	// the defaults (inline in the surface constructor; the all-star time is left unset)
	WeaponSetup1stPlaceAttackRow()
	{
		m_timeToHitMineA = 1.0f;
		m_timeToHitMineB = 1.0f;
		m_timeToHitMineC = 1.0f;
		m_rowDistAllStar = 20.0f;
		m_rowDistA = 10.0f;
		m_rowDistB = 5.0f;
		m_rowDistC = 3.0f;
		m_minDistZ = 1.0f;
		m_maxDistZ = 100.0f;
		m_minRandYOffset = 0.0f;
		m_maxRandYOffset = 0.0f;
	}
	float m_timeToHitMineA;         // +0x00
	float m_timeToHitMineB;         // +0x04
	float m_timeToHitMineC;         // +0x08
	float m_timeToHitMineAllStar;   // +0x0C
	float m_rowDistAllStar;         // +0x10
	float m_rowDistA;               // +0x14
	float m_rowDistB;               // +0x18
	float m_rowDistC;               // +0x1C
	float m_minDistZ;               // +0x20
	float m_maxDistZ;               // +0x24
	float m_minRandYOffset;         // +0x28
	float m_maxRandYOffset;         // +0x2C
};

struct WeaponSetup1stPlaceAttackSurface
{
	WeaponSetup1stPlaceAttackSurface();             // 0x008B3F70
	float m_fireDelay;                              // +0x00
	WeaponSetup1stPlaceAttackRow m_rows[10];        // +0x04
	float m_unknown1E4;                            // +0x1E4
	float m_unknown1E8;                            // +0x1E8
	float m_unknown1EC;                            // +0x1EC
	float m_unknown1F0;                            // +0x1F0
	float m_travelToMineSpeed;                      // +0x1F4
	float m_beeModelScale;                          // +0x1F8
	unsigned int m_maxMinesPerRow;                  // +0x1FC
	float m_mineRadius;                             // +0x200
	float m_mineCellRadius;                         // +0x204
	float m_rearFireFixedDist;                      // +0x208
	float m_flyAwayAccn;                            // +0x20C
	float m_flyAwayMaxSpeed;                        // +0x210
	float m_flyAwayBeforeEndAnimOffTime;            // +0x214
	float m_flyAwayBeforeEndTime;                   // +0x218
	float m_unknown21C;                            // +0x21C
	float m_mineModelOffsetY;                       // +0x220
	float m_avoidTriggerDist;                       // +0x224
	float m_avoidAccn;                              // +0x228
	float m_avoidMaxSpeed;                          // +0x22C
	float m_avoidYDist;                             // +0x230
	float m_avoidDccn;                              // +0x234
	float m_avoidPauseDuration;                     // +0x238
	float m_mineCollisionYScale;                    // +0x23C
	float m_mineCollisionYOffset;                   // +0x240
};

// a row of the grid: a bit per cell and the number of cells
struct DropPatternRow
{
	DropPatternRow()
	{
		m_bits = 0;
		m_cells = 0;
	}

	unsigned int m_bits;
	unsigned int m_cells;
};

// WeaponObject_1stPlaceAttack::DropPatternGrid
struct DropPatternGrid
{
	DropPatternRow m_invalid[30];                       // +0x000
	DropPatternRow m_transform[30];                     // +0x0F0
	Racer* m_pRacer;                                  // +0x1E0
	unsigned int m_launch;                              // +0x1E4
	int m_useCount;                                     // +0x1E8
	int m_transformRow;                                 // +0x1EC
	TriggerPhantomCollisionListener* m_pListener;     // +0x1F0

	DropPatternGrid()
	{
		Reset();
	}

	void Reset();                                                                       // 0x007EE970
	int SetTransformRow(unsigned int row, TriggerPhantomCollisionListener* listener); // 0x007EEA00
};

// WeaponObject_1stPlaceAttack::DropPatternsArray: the four grids that the mines of up to four
// launches share (one static instance, 0x00C4D2B0)
struct DropPatternsArray
{
	DropPatternGrid m_grids[4];                         // +0x000

	DropPatternsArray();                                                                // 0x007EF260
	int GetPatternGrid(Racer* racer, unsigned int launch, DropPatternGrid** grid);    // 0x007EDC40
	void ReturnPatternGrid(DropPatternGrid* grid);                                      // 0x007EE9C0
};

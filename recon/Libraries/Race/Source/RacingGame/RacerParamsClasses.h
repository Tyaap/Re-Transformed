#pragma once
// Hand-written. The two racer parameter blocks that have nested types, which the generated headers can only show as namespaces:
// RacerParamsCollision (the four vehicles' wall collision blocks, the vehicle weights, the vehicle-vehicle and wall values and
// the plane / boat avoidance) and RacerParamsBumpySurfaces (one bump definition each for light, medium and heavy bumps). Both sit
// by value in RacerParams.
// Known: the sizes and offsets (RacerParams::Serialise and the constructors), the class and function names (the original's
// symbols) and the XML names the members are saved under. Assumed: the member names (from the XML names) and the names of
// AvoidParams and VehicleWeight (the original's symbols do not name them).
class SlXMLAttribute;

class RacerParamsCollision
{
public:
	// one vehicle type's wall collision ("WallCollision" / Car, Boat, Plane, HoverPlane)
	class WallParams
	{
	public:
		WallParams();                                                                   // 0x00801210
		void Serialise(const char* name, SlXMLAttribute* parent, unsigned int flags); // 0x008012B0

		unsigned int m_enable;                  // +0x00
		unsigned int m_extraTurn;               // +0x04
		float m_turnRateAtMax;                  // +0x08
		float m_turnRateAtMin;                  // +0x0C
		float m_minSpeedMph;                    // +0x10
		float m_maxSpeedMph;                    // +0x14
		float m_turnFadeInTime;                 // +0x18
		unsigned int m_scrapeSlowdown;          // +0x1C
		float m_scrapeMinTime;                  // +0x20
		float m_scrapeMaxTime;                  // +0x24
		float m_scrapeFrictionMul;              // +0x28
		float m_scrapeMinSpeed;                 // +0x2C
		float m_scrapeMinAngleDegs;             // +0x30
		float m_scrapeMaxAngleDegs;             // +0x34
		unsigned int m_impactSlowdown;          // +0x38
		unsigned int m_impactPostSlowdown;      // +0x3C
		unsigned int m_impactSlide;             // +0x40
		float m_impactAngleForMaxSlowDegs;      // +0x44
		float m_impactAngleForMinSlowDegs;      // +0x48
		float m_impactSlowdownMul;              // +0x4C
		float m_impactSlideTime;                // +0x50
		float m_impactPostSlideSpeedLossTime;   // +0x54
	};

	// the weight multipliers ("Weight"): light, medium, heavy; the slowdown ones; the all-star
	// power's (all 1.0 until the collision constructor sets them)
	struct VehicleWeight
	{
		VehicleWeight()
		{
			m_weightMul[0] = 1.0f;
			m_weightMul[1] = 1.0f;
			m_weightMul[2] = 1.0f;
			m_slowdownWeightMul[0] = 1.0f;
			m_slowdownWeightMul[1] = 1.0f;
			m_slowdownWeightMul[2] = 1.0f;
			m_allStarPowerWeightMul = 1.0f;
		}

		float m_weightMul[3];                   // +0x00
		float m_slowdownWeightMul[3];           // +0x0C
		float m_allStarPowerWeightMul;          // +0x18
	};

	// one vehicle type's avoidance ("PlaneAvoid" / "BoatAvoid")
	struct AvoidParams
	{
		unsigned int m_enable;                  // +0x00
		float m_lookaheadTimeToAvoid;           // +0x04
		float m_maxSteerAmount;                 // +0x08
		float m_steerPowerForAngle;             // +0x0C
		float m_steerAccelRate;                 // +0x10
		float m_minSphereSize;                  // +0x14
		float m_maxSphereSize;                  // +0x18
		float m_penetrationAccel;               // +0x1C
		float m_velocityAccel;                  // +0x20
	};

	RacerParamsCollision();                                                 // 0x00802BD0
	void Serialise(SlXMLAttribute* parent, unsigned int flags);           // 0x00801600

	WallParams m_car;                           // +0x000
	WallParams m_boat;                          // +0x058
	WallParams m_plane;                         // +0x0B0
	WallParams m_hoverPlane;                    // +0x108
	VehicleWeight m_weight;                     // +0x160
	float m_slowdownWeightTimer;                // +0x17C
	float m_aiWeightMul;                        // +0x180
	float m_maxSpeedForSoftCollisionMph;        // +0x184
	float m_maxSpeedForMedCollisionMph;         // +0x188
	float m_boatJumpMaxAngImpulse;              // +0x18C
	float m_boatJumpMaxSpeedForMaxAngReactionMph;   // +0x190
	float m_sidePushForceMul;                   // +0x194
	float m_sidePushMaxSideSpeedMph;            // +0x198
	float m_sidePushRelVelScale;                // +0x19C
	float m_impactSpeedPreserve;                // +0x1A0
	float m_impactAngleForceOutOfDrift;         // +0x1A4
	float m_scrapeTimeLoseDrift;                // +0x1A8
	AvoidParams m_planeAvoid;                   // +0x1AC
	AvoidParams m_boatAvoid;                    // +0x1D0
	unsigned int m_debugInfo;                   // +0x1F4
};

class RacerParamsBumpySurfaces
{
public:
	// one bump definition ("BumpySurfaces" / Light, Medium, Heavy); the constructor is inlined
	class sBumpDef
	{
	public:
		sBumpDef()
		{
			m_amplitude = 0.1f;
			m_force = 0;
			m_waveLength = 1.0f;
			m_heightAdjust = 0.0f;
			m_maxTimePerCycle = 0.25f;
			m_bodyVisualMul = 1.0f;
			m_wheelVisualMul = 1.0f;
		}
		void Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags);  // 0x008021F0

		float m_amplitude;                      // +0x00
		float m_waveLength;                     // +0x04
		float m_heightAdjust;                   // +0x08
		float m_maxTimePerCycle;                // +0x0C
		float m_bodyVisualMul;                  // +0x10
		float m_wheelVisualMul;                 // +0x14
		unsigned int m_force;                   // +0x18
	};

	RacerParamsBumpySurfaces();                                             // 0x00802330

	sBumpDef m_light;                           // +0x00
	sBumpDef m_medium;                          // +0x1C
	sBumpDef m_heavy;                           // +0x38
};

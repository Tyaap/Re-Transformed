#pragma once
#include "WeaponLaunchSetupData.h"
#include "Libraries/Race/Source/RacingGame/WeaponHomingChaseMode.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/RacingGame/WeaponTargetLocatorSetup.h"

class SlXMLAttribute;

class WeaponSetup_RCHomingMissile
{
public:
	// The vehicle block (0xC8 bytes); the setup
	// keeps one for the car, the boat and the plane. Laid out from the
	// setup's Serialise: the names follow the saved "<Class>_<Name>" strings. The missile copies the
	// block of its drive mode (WeaponObject_RCHomingMissile::m_setup) and changes some values in the
	// copy while it travels. Unnamed values are not serialised.
	struct WeaponSetup_RCVehicle
	{
		// One vehicle block's defaults (the chase mode and launch vectors constructed first); the XML may
		// override them. The max roll is pi/4 and the steering yaw rate pi/3.
		WeaponSetup_RCVehicle()  // 0x007E71C0
		{
			m_altInitialSpeedMPH = 0.0f;
			m_acceleration = 5000.0f;
			m_avoidDccn = 2000.0f;
			m_maxSpeedMPH = 100.0f;
			m_rollRateRPS = 0.25f;
			m_maxRoll = kQuarterPi;
			m_steeringYawRate = 1.0471976f;
			m_maxPitch = 0.7f;
			m_turnToTargetThreshold = 10.0f;
			m_unknown30 = 40.0f;
			m_turnToRacingLineDelay = 2.0f;
			m_travelForwardsDuration = 1.0f;
			m_unknown3C = 4.0f;
			m_unknown40 = 1.0f;
			m_boostBreakLockOnDist = 7.0f;
			m_maxTargetSearchDist = 100.0f;
			m_reloadTime = 1.0f;
			m_modelScale = 1.0f;
			m_matchSpeedDuration = 3.0f;
			m_matchSpeedMin = 10.0f;
			m_matchSpeedMod = 1.1f;
			m_maxAvoidLookAhead = 20.0f;
			m_avoidVolumWidthHieght = 2.0f;
			m_forceChaseModeActiveDistance = 0.0f;
			m_aimDistanceMultiplier = 1.0f;
		}
		float m_altInitialSpeedMPH; // +0x00
		float m_matchSpeedMin; // +0x04
		float m_matchSpeedDuration; // +0x08
		float m_matchSpeedMod; // +0x0C
		float m_acceleration; // +0x10
		float m_avoidDccn; // +0x14
		float m_maxSpeedMPH; // +0x18
		float m_rollRateRPS; // +0x1C plane only
		float m_maxRoll; // +0x20 boat and plane
		float m_steeringYawRate; // +0x24
		float m_maxPitch; // +0x28 plane only
		float m_turnToTargetThreshold; // +0x2C
		float m_unknown30; // +0x30
		float m_turnToRacingLineDelay; // +0x34
		float m_travelForwardsDuration; // +0x38
		float m_unknown3C; // +0x3C
		float m_unknown40; // +0x40
		WeaponSetupChaseMode m_chaseMode; // +0x44
		float m_boostBreakLockOnDist; // +0x84
		float m_maxTargetSearchDist; // +0x88
		WeaponLaunchSetupData m_launchVectors; // +0x8C
		float m_reloadTime; // +0xB0
		float m_modelScale; // +0xB4
		float m_maxAvoidLookAhead; // +0xB8
		float m_avoidVolumWidthHieght; // +0xBC
		float m_forceChaseModeActiveDistance; // +0xC0
		float m_aimDistanceMultiplier; // +0xC4
	};

	WeaponSetup_RCHomingMissile();  // 0x007F2FC0
	void Serialise(SlXMLAttribute* parent, unsigned int flags);  // 0x008B4310

	unsigned int m_renderDebug; // +0x0
	float m_time; // +0x4
	float m_collisionRadius; // +0x8
	float m_driftLaunchAngle; // +0xC
	unsigned int m_explodeOnWallCollsion; // +0x10
	WeaponSetup_RCVehicle m_car; // +0x14
	WeaponSetup_RCVehicle m_boat; // +0xDC
	WeaponSetup_RCVehicle m_plane; // +0x1A4
	WeaponTargetLocatorSetup m_autoAim; // +0x26C
};

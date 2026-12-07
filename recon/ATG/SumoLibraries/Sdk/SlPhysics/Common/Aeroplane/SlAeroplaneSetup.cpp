// The aeroplane physics setup saved to the XML: the control speeds and powers, the main flight model (maneuverability, speeds, lift), general settings and the drift setup. SlAeroplaneSetup::SerialiseSetup runs the four in order when a parent attribute exists.
//
// Differs by design: these setup serialisers take the
// parent attribute in EAX and the flags in ESI (or the object in a stack slot) -- a link time
// calling convention that cannot be written in source -- so they are written as ordinary member
// functions of (parent, flags). The XML names, ranges and steps are from the code.
#include "SlMemory/Common/SlMemory.h"

#include "SlAeroplaneSetup.h"
#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

#include "SlPhysics/Common/SlXML.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>

class SlXMLAttribute;

void SlAeroplaneSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}

	m_general.SerialiseSetup(parent, flags);
	m_main.SerialiseSetup(parent, flags);
	m_control.SerialiseSetup(parent, flags);
	m_drift.SerialiseSetup(parent, flags);
}

// the defaults (the object in EAX in this build): a tonne, the centre of mass a little up and
// forwards, the body and wing collision boxes, and no linked parts (-1)
SlAeroplaneGeneralSetup::SlAeroplaneGeneralSetup()
{
	SlSimdMath::SlVec(0.0f, 0.5f, -0.4f, 0.0f).Store(m_centerOfMass);
	SlSimdMath::SlVec(0.5f, 1.0f, 0.3f, 0.0f).Store(m_inertia);
	m_mass = 1000.0f;
	SlSimdMath::SlVec(-0.85f, -0.5f, -1.0f, 0.0f).Store(m_collisionBodyMin);
	SlSimdMath::SlVec(0.85f, 0.5f, 1.0f, 0.0f).Store(m_collisionBodyMax);
	SlSimdMath::SlVec(-1.2f, -0.3f, -1.45f, 0.0f).Store(m_collisionWingMin);
	SlSimdMath::SlVec(1.2f, 1.2f, -0.4f, 0.0f).Store(m_collisionWingMax);
	m_collisionFilter70 = -1;
	m_collisionFilter74 = -1;
	m_collisionFilter78 = 0;
	m_restitution = 0.0f;
	m_friction = 0.0f;
	m_waterCollisionDistance = 1.0f;
	m_waterPokeAmount = 1.0f;
	m_waterPokeRadius = 5.0f;
	m_collisionFilter90 = -1;
	m_collisionFilter94 = 0;
}

// the defaults (the object in EAX in this build)
SlAeroplaneControlSetup::SlAeroplaneControlSetup()
{
	m_rudderSpeed = 2.0f;
	m_rudderRestoreSpeed = 5.0f;
	m_elevatorSpeed = 2.0f;
	m_elevatorRestoreSpeed = 5.0f;
	m_brakeSpeed = 20.0f;
	m_nitroSpeedIn = 3.0f;
	m_nitroSpeedRestore = 1.0f;
	m_octagonCircleScale = 1.0f;
	for (int i = 0; i < 7; ++i)
	{
		m_rudderControlPowers[i] = 2.0f;
		m_elevatorControlPowers[i] = 2.0f;
	}
	m_tiltRudderPower = 1.2f;
	m_tiltElevatorPower = 1.2f;
}

void SlAeroplaneControlSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Controls", flags, 1);
	SlXML::AccessGap(group, "Speeds", flags);
	SlXML::AccessF32(group, "RudderSpeed", &m_rudderSpeed, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "RudderRestoreSpeed", &m_rudderRestoreSpeed, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "ElevatorSpeed", &m_elevatorSpeed, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "ElevatorRestoreSpeed", &m_elevatorRestoreSpeed, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "BrakeSpeed", &m_brakeSpeed, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "NitroSpeedIn", &m_nitroSpeedIn, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "NitroSpeedRestore", &m_nitroSpeedRestore, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessGap(group, "WiiUOnly", flags);
	SlXML::AccessF32(group, "OctagonCircleScale", &m_octagonCircleScale, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessGap(group, "RudderPower", flags);
	SlXML::AccessF32(group, "RudderControl_Power", &m_rudderControlPowers[0], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_WiiClassic", &m_rudderControlPowers[1], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_WiiDRC", &m_rudderControlPowers[2], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_WiiRemote", &m_rudderControlPowers[3], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_WiiNunchuk", &m_rudderControlPowers[4], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_Vita", &m_rudderControlPowers[5], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "RudderControl_Power_3DS", &m_rudderControlPowers[6], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessGap(group, "ElevatorPower", flags);
	SlXML::AccessF32(group, "ElevatorControl_Power", &m_elevatorControlPowers[0], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_WiiClassic", &m_elevatorControlPowers[1], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_WiiDRC", &m_elevatorControlPowers[2], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_WiiRemote", &m_elevatorControlPowers[3], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_WiiNunchuk", &m_elevatorControlPowers[4], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_Vita", &m_elevatorControlPowers[5], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "ElevatorControl_Power_3DS", &m_elevatorControlPowers[6], flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessGap(group, "Tilt", flags);
	SlXML::AccessF32(group, "Tilt_RudderPower", &m_tiltRudderPower, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "Tilt_ElevatorPower", &m_tiltElevatorPower, flags, 0.0f, 10.0f, 0.05f);
}

void SlAeroplaneMainSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "FreeFlight_Model", flags, 1);
	SlXML::AccessGap(group, "Maneuverability", flags);
	SlXML::AccessF32(group, "YawRate", &m_yawRate, flags, 0.0f, 200.0f, 0.001f);
	SlXML::AccessF32(group, "PitchRate", &m_pitchRate, flags, 0.0f, 200.0f, 0.001f);
	SlXML::AccessF32(group, "RollRate", &m_rollRate, flags, 0.0f, 200.0f, 0.001f);
	SlXML::AccessF32(group, "Roll_Limit_Degs", &m_rollLimitDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "Pitch_Limit_Degs", &m_pitchLimitDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "AutoPitchElevatorMul", &m_autoPitchElevatorMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "AngularDrag", &m_angularDrag, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessGap(group, "BarrelRoll", flags);
	SlXML::AccessF32(group, "BarrelRollStrafeDist", &m_barrelRollStrafeDist, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollStrafeDistUp", &m_barrelRollStrafeDistUp, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollTime", &m_barrelRollTime, flags, 0.1f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "TurnWithSpeed", flags);
	SlXML::AccessCurve(group, "MaxSpeedTurnMod", &m_maxSpeedTurnMod, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessGap(group, "Speed", flags);
	SlXML::AccessF32(group, "MinSpeed", &m_minSpeed, flags, 0.0f, 300.0f, 1.0f);
	SlXML::AccessF32(group, "MaxSpeed", &m_maxSpeed, flags, 0.0f, 300.0f, 1.0f);
	SlXML::AccessF32(group, "MaxSpeedDownHill", &m_maxSpeedDownHill, flags, 0.0f, 300.0f, 1.0f);
	SlXML::AccessF32(group, "GravityMul", &m_gravityMul, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "UpDeadzone_Degs", &m_upDeadzoneDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "DownDeadzone_Degs", &m_downDeadzoneDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group, "Boost", flags);
	SlXML::AccessF32(group, "BoostMultiplier", &m_boostMultiplier, flags, 1.0f, 5.0f, 0.1f);
	SlXML::AccessGap(group, "Drag_and_Thrust", flags);
	SlXML::AccessF32(group, "Thrust", &m_thrust, flags, 0.0f, 100000.0f, 100.0f);
	SlXML::AccessF32(group, "AccelerationRate", &m_accelerationRate, flags, 0.01f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "DragLateral", &m_dragLateral, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "AirBrake", &m_airBrake, flags, 0.0f, 1000.0f, 10.0f);
	SlXML::AccessF32(group, "TurnSlowdownForce", &m_turnSlowdownForce, flags, 0.0f, 200.0f, 0.1f);
}

void SlAeroplaneGeneralSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Aircraft", flags, 1);
	SlXML::AccessGap(group, "Genric", flags);
	SlXML::AccessF32(group, "Mass", &m_mass, flags, 0.0f, 2000.0f, 1.0f);
	SlXML::AccessVector(group, "CenterOfMass", &m_centerOfMass, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessVector(group, "Inertia", &m_inertia, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessGap(group, "Collision", flags);
	SlXML::AccessVector(group, "CollisionBodyMin", &m_collisionBodyMin, flags, -10.0f, 10.0f, 0.05f);
	SlXML::AccessVector(group, "CollisionBodyMax", &m_collisionBodyMax, flags, -10.0f, 10.0f, 0.05f);
	SlXML::AccessVector(group, "CollisionWingMin", &m_collisionWingMin, flags, -10.0f, 10.0f, 0.05f);
	SlXML::AccessVector(group, "CollisionWingMax", &m_collisionWingMax, flags, -10.0f, 10.0f, 0.05f);
	SlXML::AccessGap(group, "Water", flags);
	SlXML::AccessF32(group, "Water_Poke_Amount", &m_waterPokeAmount, flags, 0.0f, 25.0f, 0.1f);
	SlXML::AccessF32(group, "Water_Poke_Radius", &m_waterPokeRadius, flags, 0.0f, 25.0f, 0.1f);
	SlXML::AccessF32(group, "WaterCollisionDistance", &m_waterCollisionDistance, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessGap(group, "Material", flags);
	SlXML::AccessF32(group, "Restitution", &m_restitution, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Friction", &m_friction, flags, 0.0f, 1.0f, 0.01f);
}

// the planes' drift defaults; the rates' own, but for the extra rate's blend
SlAeroplaneDriftSetup::SlAeroplaneDriftSetup()
{
	m_enterTime = 0.5f;
	m_allow = 1;
	m_exitTime = 0.25f;
	m_enterTurnRatePower = 2.5f;
	m_rollAngleDegs = 90.0f;
	m_rollRateMul = 1.0f;
	m_pitchRateMul = 0.35f;
	m_noThrottleExtraRudder = 0.0f;
	m_minRudder = 0.0f;
	m_maxRudder = 1.2f;
	m_rudderPower = 2.2f;
	m_extraRate.m_blendInPower = 1.4f;
	m_extraRate.m_blendInDistance = 250.0f;
	m_extraRate.m_distanceBeforeStart = 0.0f;
	m_extraRate.m_stickAdjust = 0.25f;
	m_fTiltAngleMinDegs = 5.0f;
	m_fTiltAngleMaxDegs = 30.0f;
	m_fTiltSpring = 15.0f;
	m_fTiltDamping = 1.5f;
}

void SlAeroplaneDriftSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Drift", flags, 1);
	SlXML::AccessBool(group, "Allow", &m_allow, flags);
	SlXML::AccessGap(group, "EnterAndExit", flags);
	SlXML::AccessF32(group, "EnterTime", &m_enterTime, flags, 0.01f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "ExitTime", &m_exitTime, flags, 0.01f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "ActualTurnRates", flags);
	SlXML::AccessF32(group, "EnterTurnRatePower", &m_enterTurnRatePower, flags, 1.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "MaxRudder", &m_maxRudder, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "MinRudder", &m_minRudder, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "NoThrottleExtraRudder", &m_noThrottleExtraRudder, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "RudderPower", &m_rudderPower, flags, 1.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "PitchRateMul", &m_pitchRateMul, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "VisualAngles", flags);
	SlXML::AccessF32(group, "RollAngleDegs", &m_rollAngleDegs, flags, 0.0f, 180.0f, 1.0f);
	SlXML::AccessF32(group, "RollRateMul", &m_rollRateMul, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "fTiltAngleMinDegs", &m_fTiltAngleMinDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fTiltAngleMaxDegs", &m_fTiltAngleMaxDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fTiltSpring", &m_fTiltSpring, flags, 1.0f, 50.0f, 0.5f);
	SlXML::AccessF32(group, "fTiltDamping", &m_fTiltDamping, flags, 0.5f, 2.5f, 0.05f);
	m_stickRate.SerialiseSetup(group, flags);
	m_extraRate.SerialiseSetup(group, flags);
}

SlAeroplaneSetup::SlAeroplaneSetup()
{
	m_pGetWaterPropertiesBatch = 0;
}

// the defaults (the object in ESI in this build)
SlAeroplaneMainSetup::SlAeroplaneMainSetup()
{
	m_rollRate = 6.0f;
	m_pitchRate = 6.0f;
	m_yawRate = 6.0f;
	m_rollLimitDegs = 50.0f;
	m_pitchLimitDegs = 70.0f;
	m_autoPitchElevatorMul = 0.65f;
	m_maxSpeed = 150.0f;
	m_maxSpeedDownHill = 160.0f;
	m_upDeadzoneDegs = 25.0f;
	m_downDeadzoneDegs = 15.0f;
	m_minSpeed = 30.0f;
	m_barrelRollStrafeDist = 16.0f;
	m_barrelRollStrafeDistUp = 16.0f;
	m_barrelRollTime = 0.8f;
	m_gravityMul = 3.0f;
	m_turnSlowdownForce = 10.0f;
	m_angularDrag = 20.0f;
	const float turnMod[6] = { 1.2f, 1.16f, 1.12f, 1.08f, 1.04f, 1.0f };
	m_maxSpeedTurnMod.Initialise(6, turnMod);
	m_boostMultiplier = 2.0f;
	m_dragLateral = 70.0f;
	m_accelerationRate = 5.0f;
	m_thrust = 12000.0f;
	m_airBrake = 500.0f;
}

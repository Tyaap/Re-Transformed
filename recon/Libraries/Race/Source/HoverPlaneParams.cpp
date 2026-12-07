// Saves/loads the "HoverPlaneResponse" tuning: the surface ray lengths, the normal blending, the hover force settings, the elevator
// settings, the roll preserving values and two flags.
// Layout (0x54 bytes, floats unless noted): render debug (bool), ray lengths and offset, hover forces, elevators, two flags (bool),
// roll preserve, normal blend lerps, respot time / distance. The class has no generated members, so the values are reached by
// offset (Float/Flag); the "Misc" gap name is a string.
#include "Libraries/Race/Source/HoverPlaneParams.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneHover.h"

class SlXMLAttribute;

void HoverPlaneParams::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "HoverPlaneResponse", flags, 1);

	SlXML::AccessGap(group, "Debug", flags);
	SlXML::AccessBool(group, "renderDebug", &m_renderDebug, flags);

	SlXML::AccessGap(group, "SurfaceRay", flags);
	SlXML::AccessF32(group, "rayLengthMin", &m_rayLengthMin, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "rayLengthMax", &m_rayLengthMax, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "rayLengthIncreaseRate", &m_rayLengthIncreaseRate, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "rayLengthDecreaseRate", &m_rayLengthDecreaseRate, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "raySplitDistance", &m_raySplitDistance, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "rayOffset", &m_rayOffset, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "TimeOffTrackForRespot", &m_timeOffTrackForRespot, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "DistOffTrackForRespot", &m_distOffTrackForRespot, flags, 0.0f, 10.0f, 0.1f);

	SlXML::AccessGap(group, "NormalBlend", flags);
	SlXML::AccessF32(group, "fYawRollLerp", &m_yawRollLerp, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "fPitchLerp", &m_pitchLerp, flags, 0.0f, 60.0f, 0.1f);

	SlXML::AccessGap(group, "HoverForces", flags);
	SlXML::AccessF32(group, "targetHeightOffset", &m_targetHeightOffset, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "targetHeightMin", &m_targetHeightMin, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "maxHeight", &m_maxHeight, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "repulsionAccel", &m_repulsionAccel, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(group, "antiVelocityAccel", &m_antiVelocityAccel, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(group, "waveVelocityAccel", &m_waveVelocityAccel, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(group, "atrractionAccelOnLand", &m_attractionAccelOnLand, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(group, "atrractionAccelOnWater", &m_attractionAccelOnWater, flags, 0.0f, 1000.0f, 0.1f);

	SlXML::AccessGap(group, "Elevators", flags);
	SlXML::AccessF32(group, "elevatorPower", &m_elevatorPower, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "elevatorAccel", &m_elevatorAccel, flags, 0.0f, 500.0f, 0.1f);
	SlXML::AccessF32(group, "elevatorMax", &m_elevatorMax, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "avoidElevatorMul", &m_avoidElevatorMul, flags, 0.0f, 10.0f, 0.1f);

	SlXML::AccessGap(group, "RollPreserve", flags);
	SlXML::AccessF32(group, "fRollMulPreserve", &m_rollMulPreserve, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(group, "fMaxHeightRollRatio", &m_maxHeightRollRatio, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fMinHeightRollRatio", &m_minHeightRollRatio, flags, 0.0f, 10.0f, 0.1f);

	SlXML::AccessGap(group, "Misc", flags);
	SlXML::AccessBool(group, "useWaterQuadNormal", &m_useWaterQuadNormal, flags);
	SlXML::AccessBool(group, "useSplineWhenNoFloor", &m_useSplineWhenNoFloor, flags);
}

// the hover plane parameters shared by the All-Star setups serialised
void HoverPlaneParams_SerialiseShared(SlXMLAttribute* attribute, unsigned int flags)
{
	g_HoverPlaneParams.Serialise(attribute, flags);
}

#include "SlMemory/Common/SlMemory.h"
#include "BoostLevelSetup.h"
#include "SlPhysics/Common/SlXML.h"

class SlXMLAttribute;

void BoostLevelSetup::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 0);

	SlXML::AccessGap(group, "Common", flags);
	SlXML::AccessF32(group, "duration", &m_duration, flags, 0.0f, 20.0f, 0.1f);

	SlXML::AccessGap(group, "CarBoostConfig", flags);
	SlXML::AccessF32(group, "torque_car", &m_carTorque, flags, 1.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "topSpeedMul_car", &m_carTopSpeedMul, flags, 1.0f, 3.0f, 0.005f);
	SlXML::AccessF32(group, "drag_car", &m_carDrag, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "grip_car", &m_carGrip, flags, 1.0f, 5.0f, 0.01f);

	SlXML::AccessGap(group, "BoatBoostConfig", flags);
	SlXML::AccessF32(group, "propForce_boat", &m_boatPropForce, flags, 1.0f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "topSpeedMul_boat", &m_boatTopSpeedMul, flags, 1.0f, 3.0f, 0.005f);
	SlXML::AccessF32(group, "drag_boat", &m_boatDrag, flags, 0.0f, 1.0f, 0.01f);

	SlXML::AccessGap(group, "PlaneBoostConfig", flags);
	SlXML::AccessF32(group, "topSpeedMul_plane", &m_planeTopSpeedMul, flags, 1.0f, 3.0f, 0.005f);
	SlXML::AccessF32(group, "force_plane", &m_planeForce, flags, 1.0f, 5.0f, 0.1f);
}

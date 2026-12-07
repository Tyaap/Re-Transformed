#pragma once
// Hand-written. A body's rate of change of its transform: the linear and the angular velocity
// (the original's SlPhysTransformRate, named by SlPhysicsSolver::SolveApplyImpulses). Bodies
// keep two that the solver adds impulses to: the velocity change of the step and the position
// correction (penetration), both at the solver's SolveApplyImpulses.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlPhysTransformRate
{
public:
	SlSimdMath::SlVector4 m_linear;       // +0x00
	SlSimdMath::SlVector4 m_angular;      // +0x10
};

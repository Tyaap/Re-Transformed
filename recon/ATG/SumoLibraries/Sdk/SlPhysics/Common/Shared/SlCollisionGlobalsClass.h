#pragma once
// Hand-written. The collision and contact tuning values, one global object (the original's
// g_CollisionGlobals, SlCollisionGlobals.cpp; the PC's, 0x24 bytes like the original's
// symbol). The constructor (called by the start-up code) sets the defaults; the
// physics manager's constructor sets the first, second and fifth again (SetDefaultUpdateParams).
// Known: the layout and the defaults (both builds' initializers) and where each is read. Assumed:
// the class and member names.
class SlCollisionGlobals
{
public:
	SlCollisionGlobals();                   // 0x00437560

	float m_mergeDistance;                  // +0x00 0.05: a new contact this close to an old one replaces it (SlCollisionResult)
	float m_penetrationCorrection;          // +0x04 0.2: the part of a contact's depth corrected per step (SlPhysicsSolverContactConstraint::Setup)
	float m_normalWarmStart;                // +0x08 0.4: the part of a point's last normal impulse applied at set-up
	float m_frictionWarmStart;              // +0x0C 0: the same for the friction impulse
	float m_allowedPenetration;             // +0x10 0.05: depths below this are not corrected
	int m_gjkMaxIterations;                 // +0x14 255
	float m_gjkTolerance;                   // +0x18 0.0001
	int m_epaMaxIterations;                 // +0x1C 128
	float m_epaTolerance;                   // +0x20 0.0001
};

extern SlCollisionGlobals g_CollisionGlobals;                               // 0x00EBEEF0

#pragma once
// Hand-written. A collision's severity and direction (Types.h only forward declares the classes):
// one 32-bit value each, filled through references by the vehicle to vehicle gameplay hook
// (RacerCollisionListener::UpdateVehicleToVehicleCollisionGameplay).
class eCollisionSeverity
{
public:
	int m_value;
};

class eCollisionDirn
{
public:
	int m_value;
};

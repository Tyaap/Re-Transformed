#pragma once

class SlBody;
class SlBodyTimeStep;
class SlCollisionPoint;
namespace SlSimdMath { class SlVector4; }

class RacerCollisionResponseVehicleVehicle
{
public:
	void Reset();  // 0x0075B850
	~RacerCollisionResponseVehicleVehicle();  // 0x0075B850
	void Update(float);  // 0x0068CB30 (empty; called by RacerCollisionResponseCar/Boat/Plane::Update)
	RacerCollisionResponseVehicleVehicle(unsigned int value);
	unsigned int Process(SlCollisionPoint* point, const SlSimdMath::SlVector4& up, SlBody*, const SlBodyTimeStep&);  // 0x008D4E50

	unsigned int m_keepLevel; // +0x0
};

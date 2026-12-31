#pragma once
#include "Libraries/Race/Source/MiniMapSetup.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class Racer;
class SlCameraSubject;
namespace SlSimdMath { class SlVector4; }

namespace MiniMap
{
class MiniMapCamera : public SlCameraBase
{
public:
	virtual ~MiniMapCamera(); // 0x00861720
	virtual void OnUpdate(float dt); // 0x00861E50
	virtual void Update(float dt); // 0x00861CC0

	void GetCameraUp(SlSimdMath::SlVector4& axis) const;  // 0x00861D60

	MiniMapCamera();  // 0x008613B0
	void Destroy();  // 0x00861760
	void BuildProjMatrix();  // 0x008617A0
	void Create(Racer* racer);  // 0x00861B30

	Racer* m_pRacer; // +0x80
	SlCameraSubject* m_subjects[3]; // +0x84
	SlSimdMath::SlMatrix4 m_view; // +0x90
	SlSimdMath::SlMatrix4 m_projection; // +0xD0
	const MiniMap::MiniMapSetup::Camera* m_pSetup; // +0x110
	SlSimdMath::SlVector4 m_up; // +0x120
};
}

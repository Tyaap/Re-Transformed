#pragma once
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "SeCore/Common/SePtr.h"

class SeInstanceCameraNode;

class CameraBase
{
public:
	virtual ~CameraBase() { m_pCameraNode = 0; } // 0x0079DC00
	virtual void Update(float) = 0;

	CameraBase();  // inline (Libraries/Race/Source/RacingGame/CameraBase.inl): every game camera's constructor builds it

	SePtr<SeInstanceCameraNode> m_pCameraNode; // +0x4
};

#include "SlPhysics/Common/Shared/SlCameraComponentCollision.h"

class Racer;
class SlCameraBase;
class SlCameraSubject;
namespace SlSimdMath { class SlVector4; }

// base SlCameraComponentCollisionCallback
class GameCamera : public CameraBase, public SlCameraComponentCollisionCallback
{
public:
	// The index into m_pCameras (m_type, SwitchTo). Guessed: the names.
	enum eCameraType
	{
		kCamera_Chase = 0,
		kCamera_Plane = 1,
		kCamera_Boat = 2,
		kCamera_AllStar = 3,
		kCamera_TrackSide = 4,
		kCamera_Free = 5,
		kCamera_Orbital = 6,
		kCamera_Weapon = 7,
		kCamera_TrackPreview = 8,
		kCamera_Custom = 9,
		kCamera_Replay = 10,
		kCamera_Versus = 11,
		kCamera_PursuitEnd = 12,
		kCamera_Count = 13
	};

	virtual ~GameCamera(); // 0x00766340
	virtual void Update(float) override; // 0x007653B0
	virtual bool IsGameCamera() const { return true; } // 0x005FE060

	void SwitchTo(int cameraType);  // 0x00764840
	void BlendTo(int cameraType, float time);  // 0x007649A0
	virtual void OnAddPoint(SlCollisionPoint* point);  // 0x007646C0
	virtual bool OnRayHit(const SlCollisionRayCastResult& result);  // 0x00764710
	void HandleRespotFreeze(float dt);  // 0x007644B0
	virtual void OnCustomCollision(SlCameraInfo* info, SlCameraComponentCollisionInstance* collision);  // 0x00764750

	void Reset();  // 0x00764420
	void AddToWorld();  // 0x00764690
	GameCamera(Racer* racer);  // 0x00764A40

	Racer* m_pRacer; // +0x10
	SlCameraSubject* m_pSubjectCar; // +0x14
	SlCameraSubject* m_pSubjectAir; // +0x18
	SlCameraSubject* m_pSubjectBoat; // +0x1C
	SlCameraSubject* m_pSubjectPreview; // +0x20
	SlCameraComponentCollisionInstance m_collision; // +0x30
	SlCameraBase* m_pCameras[kCamera_Count]; // +0x450
	unsigned int m_type; // +0x484
	unsigned int m_previousType; // +0x488
	SlSimdMath::SlVector4 m_subjectPosition; // +0x490
	SlCameraInfo* m_pInfo; // +0x4A0
	SlCameraSubject* m_pSettleSubject; // +0x4A4
	float m_blendTime; // +0x4A8
	float m_blendLength; // +0x4AC
	SlCameraInfo m_blendedInfo; // +0x4B0
	SlCameraInfo m_previousInfo; // +0x4F0
	int m_settleCamera; // +0x530
	float m_settleDirX; // +0x534  Guessed: the name.
	float m_settleDirZ; // +0x538  Guessed: the name.
	float m_delay; // +0x53C seconds (updates in the original)
	unsigned int m_armed; // +0x540
};

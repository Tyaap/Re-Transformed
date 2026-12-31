#pragma once
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class SlCameraComponentCollisionDef;
class SlCameraComponentCollisionListener;
class SlCameraComponentCommon;
class SlCameraInfo;
class SlPhysicsManager;
struct SlCameraComponentCollisionCallback;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentCollisionInstance : public SlCollisionListener
{
public:
	SlCameraComponentCollisionInstance();  // 0x004BF6F0
	virtual ~SlCameraComponentCollisionInstance();
	virtual void OnAddPoint(SlCollisionPoint* point);  // 0x004BFD10
	void SetName(const char* name, const char* rayName);  // 0x004BF920
	void AddCollisionToWorld(SlPhysicsManager* manager, unsigned int add, unsigned int rayFlags, unsigned int flags, unsigned int type);  // 0x004BF9A0
	void Update(const SlCameraComponentCommon& common, SlCameraInfo& info, const SlCameraComponentCollisionDef& def);  // 0x004BFAA0
	void UpdatePhantomOverlap(const SlSimdMath::SlVector4& push);  // 0x004BFE40
	void DoRayCast(const SlSimdMath::SlVector4& from);  // 0x004BFF90
	void DoMinDistCheckSimple();  // 0x004C0070
	void DoMinDistCheck();  // 0x004C0150
	void DoBlending();  // 0x004C03C0

	unsigned int m_rayCollisionMask; // +0x8
	SlCollisionPhantom m_phantom; // +0x10
	SlCollisionRay m_ray; // +0x170
	SlCollShapeSphere* m_pSphere; // +0x3C0
	unsigned int m_rayCollisionFlags; // +0x3C4
	SlSimdMath::SlVector4 m_overlapOffset; // +0x3D0
	SlSimdMath::SlVector4 m_resolvedPosition; // +0x3E0
	SlSimdMath::SlVector4 m_localPosition; // +0x3F0
	float m_blendTime; // +0x400
	unsigned int m_collided; // +0x404
	SlCameraInfo* m_pInfo; // +0x408
	const SlCameraComponentCommon* m_pCommon; // +0x40C
	const SlCameraComponentCollisionDef* m_pDef; // +0x410
	SlCameraComponentCollisionListener* m_pListener; // +0x414
	SlCameraComponentCollisionCallback* m_pCallback; // +0x418
};

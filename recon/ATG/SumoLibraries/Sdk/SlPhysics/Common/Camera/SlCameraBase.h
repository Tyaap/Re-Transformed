#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlCameraInfoClass.h"

class SlCameraComponentCollisionInstance;
class SlCameraSubject;
class SlPhysicsManager;
class SlXMLAttribute;

class SlCameraBase
{
public:
	virtual ~SlCameraBase();
	virtual void AddCollisionToWorld(SlPhysicsManager*, unsigned int, unsigned int, unsigned int, unsigned int);
	virtual void Serialise(SlXMLAttribute*, unsigned int) {}
	virtual void OnUpdate(float) = 0;

	SlCameraBase(const char* name);  // 0x004BE630
	void Update(float dt);  // 0x004BE6B0
	void SetSubject(SlCameraSubject* subject, bool changed);  // 0x004BE6E0

	SlCameraInfo m_info; // +0x10
	char m_name[32]; // +0x50
	SlCameraSubject* m_pSubject; // +0x70
	unsigned int m_subjectChanged; // +0x74
	SlCameraComponentCollisionInstance* m_pCollision; // +0x78
};

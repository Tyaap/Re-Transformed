// SlCameraBase has virtual functions: the destructor, AddCollisionToWorld, Serialise and OnUpdate(float) (pure
// virtual).
#include "SlMemory/Common/SlMemory.h"
#include "SlCameraBase.h"
#include "SlCameraSubject.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include <string.h>

class SlPhysicsManager;

using SlSimdMath::SlVector4;

SlCameraBase::SlCameraBase(const char* name)
{
	m_pSubject = 0;
	m_subjectChanged = 1;
	m_pCollision = 0;

	strncpy_s(m_name, name, _TRUNCATE);
}

SlCameraBase::~SlCameraBase()
{
}

void SlCameraBase::Update(float dt)
{
	OnUpdate(dt);

	m_subjectChanged = 0;
	if (m_pSubject != 0)
	{
		m_pSubject->ResetFrameVars();
	}
}

void SlCameraBase::SetSubject(SlCameraSubject* subject, bool changed)
{
	m_pSubject = subject;
	if (changed)
	{
		m_subjectChanged = 1;
	}
}

void SlCameraBase::AddCollisionToWorld(SlPhysicsManager*, unsigned int, unsigned int, unsigned int, unsigned int)
{
}

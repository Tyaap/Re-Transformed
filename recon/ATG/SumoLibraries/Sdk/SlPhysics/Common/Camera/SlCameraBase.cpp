// SlCameraBase has virtual functions: the destructor, AddCollisionToWorld,
// Serialise and OnUpdate(float) (pure virtual).
// Identifiers that are not from the matched symbols are
// descriptive guesses: the view (SlCameraInfo: PursuitCamera and VersusCamera store the eye, target and up
// vectors there), m_pCollision (the collision instance, made by AddCollisionToWorld), m_fov, m_nearClip,
// m_farClip (guessed from the defaults 45, 0.1, 20000), m_name, m_pSubject, m_subjectChanged,
// the parameter names.
#include "SlMemory/Common/SlMemory.h"
#include "SlCameraBase.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include <string.h>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class SlPhysicsManager;

using SlSimdMath::SlVector4;

SlCameraBase::SlCameraBase(const char* name)
{
	m_pSubject = 0;
	m_subjectChanged = 1;
	m_pCollision = 0;

	// copies a fixed 32 bytes from the argument, whatever the string's length.
	memcpy(m_name, name, sizeof(m_name));
	m_name[sizeof(m_name) - 1] = 0;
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

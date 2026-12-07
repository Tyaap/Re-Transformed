#include "SlMemory/Common/SlMemory.h"
#include "SlModel/Common/SlCamera.h"
#include "SlSceneCamera.h"
#include "SlSceneRtti.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

class SlRenderContext;

// The class id is allocated on first use from a global counter (a function-local static initialised on demand: the byte flag
// (bit 0), the id and the counter). Id returns the id; Is compares an id with it.
// The globals are descriptive names; the "initialised" bit mask is the guard of a static local.

int SlSceneRtti::Id() const
{
	return SlSceneCamera::ClassId();
}

int SlSceneRtti::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// The camera's world matrix and the view matrix, its general inverse. The render
// context is not used.

void SlSceneCamera::SetWorldMatrix(SlRenderContext&, const SlSimdMath::SlMatrix4& world)
{
	using namespace SlSimdMath;
	m_worldMatrix.row[0] = world.row[0];
	m_worldMatrix.row[1] = world.row[1];
	m_worldMatrix.row[2] = world.row[2];
	m_worldMatrix.row[3] = world.row[3];
	InverseN(SlMatN(SlVec(m_worldMatrix.row[0]), SlVec(m_worldMatrix.row[1]), SlVec(m_worldMatrix.row[2]), SlVec(m_worldMatrix.row[3]))).Store(m_viewMatrix);
}

// The constructor: no layers, draw flags or gather mask, every window, no camera, and the world and
// view matrices the identity.

SlSceneCamera::SlSceneCamera()
{
	m_layerMask = 0;
	m_drawFlags = 0;
	m_gatherMask = 0;
	m_unknown18 = 0;
	m_windowMask = 0xFFFFFFFF;
	SlSimdMath::SetSharedIdentity(m_worldMatrix, m_viewMatrix);
}

int SlSceneCamera::Id() const  // 0x00637120
{
	return ClassId();
}

int SlSceneCamera::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneCamera::Id()))
	{
		return 1;
	}
	return SlSceneObject::Is(id) != 0;
}

void SlSceneRtti::OnRefCount0()
{
}

// the camera is counted as a resource (released by its SlResPtr)
SlSceneCamera::~SlSceneCamera()
{
}

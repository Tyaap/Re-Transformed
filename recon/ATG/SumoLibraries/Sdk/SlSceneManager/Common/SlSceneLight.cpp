// The scene light's own members: construction, its class id test and destruction.
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlMemory/Common/SlMemory.h"

// a scene entity with no light data yet
SlSceneLight::SlSceneLight()
{
	m_castShadows = 0;
}

int SlSceneLight::Id() const  // 0x00636BC0
{
	return SlSceneLight::ClassId();
}

int SlSceneLight::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneLight::ClassId()) || id == static_cast<unsigned int>(SlSceneEntity::ClassId()))
	{
		return 1;
	}
	return SlSceneObject::Is(id) != 0;
}

// the library light let go (the base destructors have nothing to do)
SlSceneLight::~SlSceneLight()
{
	m_light.Reset();
}

// Identifiers that are not from the matched symbols are
// descriptive guesses: m_pBaseCamera, m_fov, kMaxFarPlane, the parameter names
// and locals. The SeInstanceCameraNode fields used here are the ones its attribute table
// registers as "VerticalFov", "NearPlane" and "FarPlane".
#include "MayaCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kMaxFarPlane = 20000.0f;
}

// the constructor: no base camera, field of view -1 (not set), the rest cleared
MayaCamera::MayaCamera()
{
	m_fov = -1.0f;
	m_pBaseCamera = 0;
	m_pTarget = 0;
	m_unknown10 = 0;
	m_flags = 0;
}

MayaCamera::~MayaCamera()
{
	m_pBaseCamera = 0;
	m_pTarget = 0;
	m_unknown10 = 0;
}

void MayaCamera::SetBaseCamera(SeInstanceCameraNode* camera)
{
	m_pBaseCamera = camera;
	if (camera != 0)
	{
		camera->m_cameraFlags.m_leftHanded = 1;
	}
}

void MayaCamera::Update(float /*deltaTime*/)
{
	if (m_pBaseCamera != 0)
	{
		if (m_fov > 0.0f)
		{
			m_pBaseCamera->m_fov = m_fov;                 // VerticalFov
		}

		// The near plane is stored back unchanged.
		m_pBaseCamera->m_nearPlane = m_pBaseCamera->m_nearPlane;    // NearPlane

		const float farPlane = m_pBaseCamera->m_farPlane;      // FarPlane
		m_pBaseCamera->m_farPlane = (kMaxFarPlane < farPlane) ? kMaxFarPlane : farPlane;
	}
}

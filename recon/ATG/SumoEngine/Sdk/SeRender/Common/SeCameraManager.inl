#pragma once
#include "SeCamera.h"
#include "SeCore/Common/SePtr.h"

inline SePtr<SeInstanceCameraNode> SeCameraManager::GetDebugCamera()
{
	return m_debugCamera;
}

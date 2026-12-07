#pragma once
// Hand-written. The debug camera's accessor: a header function; out of line on the
// PC at 0x0053FA10, with its first user SeWindow.cpp.
#include "SeRender/Common/SeCamera.h"

#include "SeCore/Common/SePtr.h"

inline SePtr<SeInstanceCameraNode > SeCameraManager::GetDebugCamera()
{
	return m_debugCamera;
}

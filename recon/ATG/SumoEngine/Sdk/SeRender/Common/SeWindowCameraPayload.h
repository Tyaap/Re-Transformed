#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

// File name Guessed: SeWindowCameraPayload apart from SeWindow.h, so that only its users (SeWindow.cpp,
// SeWindow_Tasks.cpp) see the identity helper and its constant rows.
// The camera payload of the window's camera task (SeWindow.cpp writes it, SeWindow_Platform.cpp
// reads it), as the window keeps it (SeWindowNode +0x100: m_viewMatrix .. m_cameraProjection).
__declspec(align(16)) struct SeWindowCameraPayload
{
	SeWindowCameraPayload()
	{
		SlSimdMath::StoreIdentity(m_matrix);
		m_aspect = 1.242f;     // 0x3F9EF9DB
		m_fovY = 15.0f;
		m_near = 0.1f;
		m_far = 20000.0f;
		m_projection = 1;
	}

	SlSimdMath::SlMatrix4 m_matrix;       // +0x00
	float m_aspect;                         // +0x40
	float m_fovY;                           // +0x44 radians (perspective) / the height (ortho)
	float m_near;                           // +0x48
	float m_far;                            // +0x4C
	int m_projection;                       // +0x50 1 = orthographic
};

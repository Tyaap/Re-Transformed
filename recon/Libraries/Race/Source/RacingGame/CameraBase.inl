#pragma once
// The game cameras' common base (GameCamera, BallCamera, PursuitCamera): a new camera
// node seeing from 0.05 to 10000.
#include "GameCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeCreateNode.h"

inline CameraBase::CameraBase()
{
	m_pCameraNode = SeCreateNode<SeInstanceCameraNode>();
	m_pCameraNode->m_nearPlane = 0.05f;
	m_pCameraNode->m_farPlane = 10000.0f;
}

#pragma once
// Hand-written. The game cameras' common base (GameCamera, BallCamera, PursuitCamera): a new camera
// node seeing from 0.05 to 10000. Inline in every PC constructor (GameCamera 0x00764A40,
// BallCamera 0x0079D8E0, PursuitCamera).
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"

inline CameraBase::CameraBase()
{
	m_pCameraNode = SeCreateNode<SeInstanceCameraNode>();
	m_pCameraNode->m_nearPlane = 0.05f;
	m_pCameraNode->m_farPlane = 10000.0f;
}

#pragma once

namespace MiniMap {
namespace MiniMapSetup {
class Camera
{
public:
    Camera();  // 0x008555A0

    float m_targetX; // +0x0
    float m_targetY; // +0x4
    float m_targetZ; // +0x8
    float m_positionX; // +0xC
    float m_positionY; // +0x10
    float m_positionZ; // +0x14
    float m_fov; // +0x18
    float m_nearPlane; // +0x1C
    float m_farPlane; // +0x20
    unsigned int m_followRacerPos; // +0x24
    unsigned int m_followRacerRot; // +0x28
    unsigned int m_followRacerRotPlanar; // +0x2C
    unsigned int m_orthographic; // +0x30
    float m_orthoSize; // +0x34
};
}
}

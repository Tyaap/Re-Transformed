#pragma once

class SeInstanceCameraNode;
class SeInstanceTransformNode;

class MayaCamera
{
public:
    virtual ~MayaCamera(); // 0x007F8D40
    virtual void Update(float); // 0x007F8DB0
    virtual bool IsGameCamera() const { return false; } // 0x005D77E0

    MayaCamera();  // 0x007F8D20
    void SetBaseCamera(SeInstanceCameraNode*);  // 0x007F8D90 [file-fp]

    SeInstanceCameraNode * m_pBaseCamera; // +0x4
    float m_fov; // +0x8
    SeInstanceTransformNode * m_pTarget; // +0xC
    unsigned int m_unknown10; // +0x10
    unsigned int m_flags; // +0x14
};

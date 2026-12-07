#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlCameraComponentCollisionListener.h"

class SlCameraComponentCollisionInstance;
class SlCollisionObject;
class SlCollisionPoint;
class TrackSideCamera;
namespace SlSimdMath { class SlVector4; }

class TrackSideCameraCollisionListener : public SlCameraComponentCollisionListener
{
public:
    virtual int GetMovementDir(const SlCameraComponentCollisionInstance&, SlSimdMath::SlVector4&, SlCollisionObject*, SlCollisionObject*, SlCollisionPoint*) override; // 0x00766760

    TrackSideCamera * m_pCamera; // +0x4
};

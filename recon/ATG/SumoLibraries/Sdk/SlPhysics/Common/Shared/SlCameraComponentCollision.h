#pragma once

class SlCameraComponentCollisionInstance;
class SlCameraInfo;
class SlCollisionPoint;
class SlCollisionRayCastResult;

struct SlCameraComponentCollisionCallback
{
public:
    virtual ~SlCameraComponentCollisionCallback() {} // 0x00764560
    virtual void OnAddPoint(SlCollisionPoint*) = 0;
    virtual bool OnRayHit(const SlCollisionRayCastResult&) = 0;
    virtual void OnCustomCollision(SlCameraInfo*, SlCameraComponentCollisionInstance*) {} // 0x0079C370
};

#pragma once

class SlCameraComponentCollisionInstance;
class SlCollisionObject;
class SlCollisionPoint;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentCollisionListener
{
public:
    virtual ~SlCameraComponentCollisionListener() {} // 0x00766660
    virtual int GetMovementDir(const SlCameraComponentCollisionInstance &, SlSimdMath::SlVector4 &, SlCollisionObject *, SlCollisionObject *, SlCollisionPoint *) = 0;
};

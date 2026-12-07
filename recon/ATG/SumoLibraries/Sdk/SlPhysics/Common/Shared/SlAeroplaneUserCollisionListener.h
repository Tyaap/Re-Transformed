#pragma once

class SlAeroplane;

class SlAeroplaneUserCollisionListener
{
public:
    virtual ~SlAeroplaneUserCollisionListener() {} // 0x007C30E0
    virtual void OnUserCollision(SlAeroplane*) = 0;
};

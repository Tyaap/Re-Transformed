#pragma once
// Hand-written; file name Guessed. What an SlAeroplane asks for its up axis each update (the game's
// RacerPlaneUpListener follows the racing line).

class SlAeroplane;
namespace SlSimdMath { class SlVector4; }

class SlAeroplaneUpAxisListener
{
public:
    virtual ~SlAeroplaneUpAxisListener() {} // 0x007D35E0
    virtual void Reset(SlAeroplane&) = 0;
    virtual const SlSimdMath::SlVector4 * Update(float, SlAeroplane&) = 0;
};

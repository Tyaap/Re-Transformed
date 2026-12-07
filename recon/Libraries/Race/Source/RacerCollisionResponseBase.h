#pragma once

class SlBody;
class SlBodyTimeStep;
class SlCollisionResult;

class RacerCollisionResponseBase
{
public:
    virtual ~RacerCollisionResponseBase(); // 0x008D8640
    virtual void Reset(); // 0x008D8630
    virtual void Update(float, SlBody*); // 0x0079C370
    virtual void Process(SlCollisionResult*, SlBody*, const SlBodyTimeStep&); // 0x004EFBF0
    virtual void OnPostSolve(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) {} // 0x004EFBF0
    virtual int GetType() const = 0;

    RacerCollisionResponseBase();  // 0x008D8610
    // ~RacerCollisionResponseBase();  // 0x008D8620

    float m_threshold; // +0x4
};

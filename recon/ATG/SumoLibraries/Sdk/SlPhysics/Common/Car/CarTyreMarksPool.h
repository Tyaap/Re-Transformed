#pragma once

class CarTyreMarkSegment;

class CarTyreMarksPool
{
public:
    CarTyreMarksPool() : m_pSegments(0), m_pFree(0), m_pReturned(0), m_numFree(0), m_numSegments(0), m_unknown14(0), m_fadeRateFull(10.0f), m_fadeRateEmpty(-30.0f) {}
    ~CarTyreMarksPool() {}
    void Return(CarTyreMarkSegment* segment);
    CarTyreMarkSegment* GetNew(CarTyreMarkSegment* newest, unsigned int continueFrom);
    void Decay();  // 0x004C1410

    CarTyreMarkSegment * m_pSegments; // +0x0
    CarTyreMarkSegment * m_pFree; // +0x4
    CarTyreMarkSegment * m_pReturned; // +0x8
    unsigned int m_numFree; // +0xC
    unsigned int m_numSegments; // +0x10
    unsigned int m_unknown14; // +0x14
    float m_fadeRateFull; // +0x18
    float m_fadeRateEmpty; // +0x1C
};

extern CarTyreMarksPool g_TyreMarkPool;                            // 0x00BC1CD0

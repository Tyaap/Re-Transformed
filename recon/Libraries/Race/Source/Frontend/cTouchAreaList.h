#pragma once
#include "TouchArea.h"
#include "Libraries/Race/Source/Frontend/TouchMenuAreaType.h"

class cTouchAreaList
{
public:
    TouchArea *GetArea(unsigned int);
    unsigned int GetNumAreas() const;  // 0x00747D30
    void ResetAreaStates();  // 0x00747D40
    // GetArea(unsigned int);  // 0x00747D60
    cTouchAreaList();  // 0x00747F60
    bool AddArea(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00747FB0
    int AddArea(const TouchAreaRect&, const TouchAreaTransform&, const TouchAreaTransform&, unsigned int, unsigned int, unsigned int);  // 0x00748020
    void AddAreas(char*, unsigned int, unsigned int, ::cTouchMenuArea::AreaType, unsigned int, unsigned int);  // 0x007480A0
    void Clear();  // 0x007481B0

    unsigned int m_count; // +0x0
    TouchArea m_areas[64]; // +0x4
};

// AddArea's whole-screen area (Guessed: name)
const unsigned int kFullScreenArea = 0xFFFFFFFF;

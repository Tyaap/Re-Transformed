#pragma once

class Racer;

class Experience
{
public:
    void Reset();  // 0x007680E0
    void StartRace(Racer*);  // 0x007681E0

    int m_totalMoveCounts[178]; // +0x0
    int m_moveCounts[178]; // +0x2C8
    int m_scores[35]; // +0x590
    unsigned int m_racerHash; // +0x61C
    int m_scoreIndex; // +0x620
};

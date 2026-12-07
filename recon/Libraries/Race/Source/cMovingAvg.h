#pragma once

class cMovingAvg
{
public:
    void AddSample(float);
    cMovingAvg(int);  // 0x0075C360

    float m_samples[32]; // +0x0
    float m_sum; // +0x80
    float m_average; // +0x84
    unsigned int m_head; // +0x88
    unsigned int m_count; // +0x8C
    unsigned int m_capacity; // +0x90
};

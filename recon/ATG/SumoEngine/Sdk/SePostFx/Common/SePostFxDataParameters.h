#pragma once

class BloomWithToneMapParameters
{
public:
    BloomWithToneMapParameters();  // 0x0052D5C0

    int m_unknown0; // +0x0
    unsigned int m_bloomEnabled; // +0x4
    float m_middleGray; // +0x8
    float m_lightPrePassFilterCutoff; // +0xC
    float m_bloomMultiplier; // +0x10
    float m_pattanaikAdaptRate; // +0x14
    float m_lightPrePassOffset; // +0x18
    unsigned int m_outputTexture; // +0x1C
    float m_blurKernelSigmaAmount; // +0x20
    float m_blueShiftScale; // +0x24
    float m_blueShiftOffset; // +0x28
    unsigned int m_blurPassCount; // +0x2C
};

class ColourGradingParameters
{
public:
    ColourGradingParameters();  // 0x0052D5A0

    int m_unknown0; // +0x0
    float m_redMultiply; // +0x4
    float m_greenMultiply; // +0x8
    float m_blueMultiply; // +0xC
    float m_blend; // +0x10
};

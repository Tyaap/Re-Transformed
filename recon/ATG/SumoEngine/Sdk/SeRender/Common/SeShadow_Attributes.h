#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SeWindowNode;

class SeShadowSettings
{
public:
    SeShadowSettings();  // 0x0054A7E0

    unsigned int m_uCascadeDimensions[4]; // +0x0
    float m_fManualSplitDistance[4]; // +0x10
    float m_fFilterScale[4]; // +0x20
    int m_bAutoSplitDistances; // +0x30
    int m_iNumSplits; // +0x34
    float m_fAutoSplitLambda; // +0x38
    float m_fAutoSplitMaxDist; // +0x3C
    float m_fLightDist; // +0x40
    float m_fBlendFactor; // +0x44
    float m_fBiasOffset; // +0x48
    float m_fBiasScale; // +0x4C
    SeWindowNode * m_pWindow; // +0x50
    unsigned int m_unknown54; // +0x54
    float m_fScale58; // +0x58
    SlSimdMath::SlMatrix4 m_fLightMatrix; // +0x60
};

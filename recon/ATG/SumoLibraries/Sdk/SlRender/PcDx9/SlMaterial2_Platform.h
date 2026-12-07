#pragma once

class SlMaterial2;
class SlRenderContext;

class SlMaterial2_Platform
{
public:
    static void Set(SlRenderContext&, SlMaterial2_Platform*, unsigned int, unsigned int, bool);  // 0x00449BA0

    SlMaterial2 * m_pMaterial; // +0x0
};

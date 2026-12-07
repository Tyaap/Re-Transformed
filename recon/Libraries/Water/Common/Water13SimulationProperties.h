#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

class SeAttribute;
class SeMenu;
class Water13Renderable;

class Water13SimulationProperties
{
public:
    void SetRenderable(const SlResPtr<Water13Renderable> &);
    Water13SimulationProperties();  // 0x00465E60
    void UpdateRenderableFill();  // 0x00465EB0 [callgraph2]
    // SetRenderable(const SlResPtr<Water13Renderable>&);  // 0x00465F10
    void RegisterAttributes(SeAttribute*, SeMenu*);  // 0x00465F80
    void TimeStep(float);  // 0x004665E0
    void Fill(bool);  // 0x004666C0
    void Empty(bool);  // 0x00466700
    void SetMaxFillValue(float);  // 0x00466740

    float m_physicsVelocityX; // +0x0
    float m_physicsVelocityZ; // +0x4
    char m_unknown8[0x8];
    float m_level; // +0x10
    float m_fillSlope; // +0x14
    float m_target; // +0x18
    float m_fillRate; // +0x1C
    float m_fillDelay; // +0x20
    float m_drainRate; // +0x24
    float m_drainDelay; // +0x28
    float m_fullOffset; // +0x2C
    float m_fillScale; // +0x30
    float m_time; // +0x34
    unsigned int m_flags; // +0x38
    float m_maxFillValue; // +0x3C
    SlResPtr<Water13Renderable> m_renderable; // +0x40
    char m_unknown44[0x4];
    unsigned int m_placedStage; // +0x48
    unsigned int m_debugFlags; // +0x4C
};

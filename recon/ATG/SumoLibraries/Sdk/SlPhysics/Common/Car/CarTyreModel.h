#pragma once
#include "CarTyreFriction.h"

class CarTyreModel
{
public:
    void Calculate();
    virtual ~CarTyreModel();
    CarTyreModel();
    void UpdateSetup() { m_pFriction->UpdateSetup(); m_pCurve->UpdateSetup(); }  // no PC copy
    // ~CarTyreModel();  // 0x004D58B0
    // ~CarTyreModel();  // 0x004D5920
    void OnCreate(CarTyreSetup&);  // 0x004D5970
    // Calculate();  // 0x004D5A70

    CarTyreModelInputParams m_input; // +0x4
    CarTyreCurveBase * m_pCurve; // +0x20
    CarTyreFrictionBase * m_pFriction; // +0x24
    float m_forwardForce; // +0x28
    float m_sideForce; // +0x2C
    float m_aligningTorque; // +0x30
    float m_peakForwardForce; // +0x34
    float m_peakSideForce; // +0x38
};

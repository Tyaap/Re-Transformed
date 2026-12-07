#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SurfaceWaveSwapDefinitionNode : public SeDefinitionNode
{
public:
    virtual ~SurfaceWaveSwapDefinitionNode(); // 0x0065ACC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0065AC50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0065AC50
    virtual SeManagerBase * GetManager() const override; // 0x0065ACA0
    virtual int GetManagerListVisible() override; // 0x0065AC60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0065AC70
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0065AC80
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0065B2C0

    static SE_RTTI m_SE_RTTI;  // 0x00EA6998

    SurfaceWaveSwapDefinitionNode();  // 0x0065AC30
};

#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class SurfaceWaveSwapInstanceNode : public SeInstanceNode
{
public:
    virtual ~SurfaceWaveSwapInstanceNode(); // 0x0065AE40
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0065B3A0
    virtual int OnCreate() override; // 0x00697580
    virtual int OnScheduledForDeletion() override; // 0x0065AD00
    virtual void OnUpdate() override; // 0x0065AD30
    virtual int OnPostLoadResolve() override; // 0x0065AEF0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0065ADE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0065ADE0
    virtual SeManagerBase * GetManager() const override; // 0x0065AE20
    virtual int GetManagerListVisible() override; // 0x0065ADF0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0065AE00
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0065AE10

    static SE_RTTI m_SE_RTTI;  // 0x00EADB98

    SurfaceWaveSwapInstanceNode();  // 0x0065ADA0

    SePtr<SeNodeBase > m_waterInstance; // +0x80
    SePtr<SeNodeBase > m_surfaceWaves; // +0x88
    unsigned int m_uiWaterInstanceUid; // +0x90
    unsigned int m_uiWaveDefinitionUid; // +0x94
    float m_fBlendTime; // +0x98
    unsigned int m_unknown9C; // +0x9C
};

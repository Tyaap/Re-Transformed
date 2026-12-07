#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class DynamicObjectDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~DynamicObjectDefinitionNode(); // 0x0067FD20
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0067FCE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0067FCE0
    virtual SeManagerBase * GetManager() const override; // 0x0067FE00
    virtual int GetManagerListVisible() override; // 0x0067FCF0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0067FD00
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067FD10
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006803A0

    static SE_RTTI m_SE_RTTI;  // 0x00EA4398

    DynamicObjectDefinitionNode();  // 0x0067FCC0
};

#include "Libraries/Water/Common/WaterFloaterHandle.h"

class SeInstanceSplineNode;
class SeManagerBase;

class DynamicObjectInstanceNode : public SeInstanceTransformNode
{
public:
    // m_controlType values; enumerator names from s_DynamicObjectControlTypeNames (the ControlType attribute enum),
    // type name guessed
    enum EControlType
    {
        ControlType_WaterFloat, ControlType_ChevronController, ControlType_FormationController, ControlType_SonicRing
    };
    virtual ~DynamicObjectInstanceNode(); // 0x00680480
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x006804C0
    virtual int OnCreate() override; // 0x0067FD60
    virtual int OnScheduledForDeletion() override; // 0x0067FE20
    virtual int OnReset() override; // 0x0067FE50
    virtual void OnPostUpdate() override; // 0x0067FD80
    virtual int OnPostLoadResolve() override; // 0x006800B0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0067FF90
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0067FF90
    virtual SeManagerBase * GetManager() const override; // 0x0067FFD0
    virtual int GetManagerListVisible() override; // 0x0067FFA0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0067FFB0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067FFC0
    virtual int InitChevronControl(); // 0x007318A0
    virtual void UpdateChevronControl(); // 0x00732180
    virtual void DebugRenderChevronControl(); // 0x0075B850
    virtual int InitFormationControl(); // 0x007325C0
    virtual void UpdateFormationControl(); // 0x007326D0
    virtual void DebugRenderFormationControl(); // 0x007325F0

    static SE_RTTI m_SE_RTTI;  // 0x00EB9760

    DynamicObjectInstanceNode();  // 0x0067FED0
    // ~DynamicObjectInstanceNode();  // 0x0067FFF0
    int InitWaterFloat();  // 0x007315B0
    void UpdateWaterFloat();  // 0x00731780

    union { unsigned int m_floater; WaterFloaterHandle m_floaterHandle; }; // +0x160
    char m_unknown164[0x4];
    unsigned int m_unknown168; // +0x168
    unsigned int m_unknown16C; // +0x16C
    unsigned int m_unknown170; // +0x170
    unsigned int m_unknown174; // +0x174
    unsigned int m_unknown178; // +0x178
    unsigned int m_unknown17C; // +0x17C
    int m_controlType; // +0x180
    SePtr<SeInstanceNode > m_pBrokenModel; // +0x184
    SePtr<SeInstanceNode > m_pExtraNode; // +0x18C
    // Guessed: the names. m_controlState: Init until the control type's Init is ready; the formation control
    // then waits for a racer (FormationIdle), the first wait, the wait between laps.
    enum
    {
        kControlState_Init = 0,
        kControlState_Ready = 1,
        kControlState_FormationIdle = 2,
        kControlState_FormationWait = 3,
        kControlState_FormationLapWait = 4
    };

    unsigned int m_controlState; // +0x194
    float m_controlTimer; // +0x198
    float m_triggerRadius; // +0x19C
    float m_releaseRadius; // +0x1A0
    float m_time1; // +0x1A4
    float m_time2; // +0x1A8
    float m_debugRadius; // +0x1AC
    float m_value2; // +0x1B0
    float m_waitTimer; // +0x1B4
    float m_waitTime; // +0x1B8
    SePtr<SeInstanceSplineNode > m_pSpline; // +0x1BC
    unsigned int m_hash; // +0x1C4
    float m_speed; // +0x1C8
    float m_along; // +0x1CC
};

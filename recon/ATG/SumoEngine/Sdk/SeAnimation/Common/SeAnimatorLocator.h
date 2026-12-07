#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionAnimatorLocatorNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionAnimatorLocatorNode() {} // 0x004F0500
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F0090
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F03E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F03E0
    virtual SeManagerBase *GetManager() const; // 0x004F03F0
    virtual int GetManagerListVisible(); // 0x004F0410
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F0440
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F0450
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x004F0810

    static SE_RTTI m_SE_RTTI;  // 0x00EB2078

    SeDefinitionAnimatorLocatorNode();  // 0x004F01B0
};

class SeManagerBase;
class SeMessageBase;

class SeInstanceAnimatorLocatorNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceAnimatorLocatorNode() {} // 0x004F0540
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F00A0
    virtual void OnMessage(SeMessageBase*) override; // 0x004F13A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F0460
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F0460
    virtual SeManagerBase *GetManager() const; // 0x004F0470
    virtual int GetManagerListVisible(); // 0x004F0490
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F04A0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F04B0
    virtual void OnUpdateWorldTransform() override; // 0x004F08F0

    int GetChannel() const;
    static SE_RTTI m_SE_RTTI;  // 0x00E9DC48

    SeInstanceAnimatorLocatorNode();  // 0x004F01D0
    // GetChannel();  // 0x004F0210

    int m_channel; // +0x160
    int m_lastJoint; // +0x164
    unsigned int m_unknown168; // +0x168
    unsigned int m_unknown16C; // +0x16C
};

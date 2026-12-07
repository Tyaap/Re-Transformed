#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlResourceCollision.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionCollisionNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionCollisionNode() {} // 0x00529DD0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052AA20
    virtual void OnDelete() override; // 0x00529E10
    virtual int OnPostLoadResolve() override; // 0x0052A620
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00529CE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00529CE0
    virtual SeManagerBase *GetManager() const; // 0x00529CF0
    virtual int GetManagerListVisible(); // 0x00529D10
    virtual unsigned int GetMetaFileSerialise() const; // 0x00529D20
    virtual void SetMetaFileSerialise(unsigned int); // 0x00529D30
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0052A930

    static SE_RTTI m_SE_RTTI;  // 0x00EA8878

    SeDefinitionCollisionNode();  // 0x00529DA0

    SeWeakPtr<SlResourceCollision > m_pResource; // +0xD0
};

class SeManagerBase;
class SlCollShape;
class SlRigidBody;

class SeInstanceCollisionNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceCollisionNode() {} // 0x00529E70
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual void OnDelete() override; // 0x0052A1C0
    virtual void OnUpdate() override; // 0x0052A880
    virtual int OnPostLoadResolve() override; // 0x0052A170
    virtual int OnCreatedObjectFromFile() override; // 0x0052AA10
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00529D40
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00529D40
    virtual SeManagerBase *GetManager() const; // 0x00529D50
    virtual int GetManagerListVisible(); // 0x00529D70
    virtual unsigned int GetMetaFileSerialise() const; // 0x00529D80
    virtual void SetMetaFileSerialise(unsigned int); // 0x00529D90
    virtual void OnRemovedFromGraph() override; // 0x00529F10
    virtual void OnAddedToGraph() override; // 0x00529F10
    virtual void OnActivateUpdate() override; // 0x00529F20
    virtual void OnDeactivateUpdate() override; // 0x00529F30
    virtual void OnUpdatedWorldMatrix() override; // 0x0052A210
    virtual int OnCreatePhysics(SeDefinitionCollisionNode *definition); // 0x0052A680

    SlCollShape *CreateShape(void *data, int type);
    static SE_RTTI m_SE_RTTI;  // 0x00EA9918

    SeInstanceCollisionNode();  // 0x00529E30
    void UpdateCollisionEnabled();  // 0x00529EB0
    // CreateShape(void*, int);  // 0x0052A020

    SlRigidBody * m_pBody; // +0x160
    int m_collisionCount; // +0x164
    int m_active; // +0x168
    int m_isDynamic; // +0x16C
};

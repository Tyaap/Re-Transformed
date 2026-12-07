#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SePtr.h"
#include "SeGraphNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class SeMessageBase;

class SeDefinitionNode : public SeGraphNode
{
public:
    virtual ~SeDefinitionNode(); // 0x00403720
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00566100
    virtual int OnScheduledForDeletion(); // 0x00565E50
    virtual void OnDelete(); // 0x00565DA0
    virtual void OnMessage(SeMessageBase *); // 0x00566640
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005621F0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005621F0
    virtual SeManagerBase *GetManager() const; // 0x00562200
    virtual int GetManagerListVisible(); // 0x00562220
    virtual unsigned int GetMetaFileSerialise() const; // 0x00562230
    virtual void SetMetaFileSerialise(unsigned int); // 0x00562240
    virtual SePtr<SeInstanceNode > Instance(const char *, SeInstanceNode *, unsigned int); // 0x00566040
    virtual void InstanceDataAndHeirarchy(SeInstanceNode *, SeInstanceNode *, unsigned int); // 0x005663C0

    static SE_RTTI m_SE_RTTI;  // 0x00EB5270

    SePtr<SeInstanceNode > GetInstance(unsigned int) const;  // 0x0044DBF0
    const Se_TPointerArray<SeInstanceNode > * GetInstances() const;  // 0x00565D90
    void RemoveInstance(SeInstanceNode*);  // 0x00565DF0
    SeDefinitionNode();  // 0x00565EE0
    // ~SeDefinitionNode();  // 0x00565F10 [scored]
    void AddInstance(SeInstanceNode*);  // 0x00566010

    Se_TPointerArray<SeInstanceNode > m_instances; // +0x68
};

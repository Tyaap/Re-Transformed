#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionAreaNode : public SeDefinitionEntityNode
{
public:
    virtual ~SeDefinitionAreaNode() {} // 0x0053E520
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053E990
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0053E480
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0053E480
    virtual SeManagerBase *GetManager() const; // 0x0053E490
    virtual int GetManagerListVisible(); // 0x0053E4B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x0053E4C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0053E4D0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0053E8A0

    static SE_RTTI m_SE_RTTI;  // 0x00EA3ED0

    SeDefinitionAreaNode();  // 0x0053E400
};

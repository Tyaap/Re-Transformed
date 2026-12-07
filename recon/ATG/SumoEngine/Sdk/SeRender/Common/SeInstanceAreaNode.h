#pragma once
#include "SeRender/Common/SeEntity.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceAreaNode : public SeInstanceEntityNode
{
public:
    virtual ~SeInstanceAreaNode(); // 0x0053E5E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*); // 0x0079C370
    virtual int OnCreatedObjectFromFile(); // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0053E560
    virtual SE_RTTI *GetSE_RTTIPtr() const; // 0x0053E560
    virtual SeManagerBase *GetManager() const; // 0x0053E570
    virtual int GetManagerListVisible(); // 0x0053E590
    virtual unsigned int GetMetaFileSerialise() const; // 0x0053E5A0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0053E5B0

    static SE_RTTI m_SE_RTTI;  // 0x00E9FD88

    SeInstanceAreaNode();  // 0x0053E5C0
};

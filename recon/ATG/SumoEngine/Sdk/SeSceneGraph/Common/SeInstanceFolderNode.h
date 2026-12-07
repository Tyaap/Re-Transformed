#pragma once
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceFolderNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceFolderNode() {} // 0x00568680
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00568C40
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005685E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005685E0
    virtual SeManagerBase *GetManager() const; // 0x005685F0
    virtual int GetManagerListVisible(); // 0x00568610
    virtual unsigned int GetMetaFileSerialise() const; // 0x00568620
    virtual void SetMetaFileSerialise(unsigned int); // 0x00568630

    static SE_RTTI m_SE_RTTI;  // 0x00EA2E30

    SeInstanceFolderNode();  // 0x00568560
};

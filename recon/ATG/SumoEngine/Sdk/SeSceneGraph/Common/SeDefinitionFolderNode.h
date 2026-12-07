#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionFolderNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionFolderNode() {} // 0x00568640
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00568C30
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00568580
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00568580
    virtual SeManagerBase *GetManager() const; // 0x00568590
    virtual int GetManagerListVisible(); // 0x005685B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005685C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005685D0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00568B40

    static SE_RTTI m_SE_RTTI;  // 0x00EB5BF0

    SeDefinitionFolderNode();  // 0x00568540
};

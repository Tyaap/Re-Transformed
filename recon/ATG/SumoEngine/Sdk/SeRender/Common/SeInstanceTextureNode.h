#pragma once
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceTextureNode : public SeInstanceNode
{
public:
    virtual ~SeInstanceTextureNode() {} // 0x00536FF0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00536F50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00536F50
    virtual SeManagerBase *GetManager() const; // 0x00536F60
    virtual int GetManagerListVisible(); // 0x00536F80
    virtual unsigned int GetMetaFileSerialise() const; // 0x00536F90
    virtual void SetMetaFileSerialise(unsigned int); // 0x00536FA0

    static SE_RTTI m_SE_RTTI;  // 0x00EB73B0

    SeInstanceTextureNode();  // 0x00536ED0
};

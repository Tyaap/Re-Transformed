#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeGiDefinitionCameraVolume : public SeDefinitionTransformNode
{
public:
    virtual ~SeGiDefinitionCameraVolume() {} // 0x005125A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00512240
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00512240
    virtual SeManagerBase *GetManager() const; // 0x00512250
    virtual int GetManagerListVisible(); // 0x00512270
    virtual unsigned int GetMetaFileSerialise() const; // 0x00512280
    virtual void SetMetaFileSerialise(unsigned int); // 0x00512290
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00513390

    static SE_RTTI m_SE_RTTI;  // 0x00EB1E18

    SeGiDefinitionCameraVolume();  // 0x005121C0
};

#pragma once
#include "SePostFx/Common/SePostFxDataParameters.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeColourGradingInstanceNode : public SeInstanceNode
{
public:
    virtual ~SeColourGradingInstanceNode(); // 0x004038E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00536C40
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403660
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403660
    virtual SeManagerBase * GetManager() const override; // 0x00403670
    virtual int GetManagerListVisible() override; // 0x00403690
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004036A0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004036B0

    SeColourGradingInstanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EB4B50

    ColourGradingParameters m_parameters; // +0x80
    char m_unknown94[0xC]; // up to the class size 0xA0
};

#pragma once
#include "SePostFx/Common/SeToneMappingRefParams.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeToneMappingRefInstanceNode : public SeInstanceNode
{
public:
    virtual ~SeToneMappingRefInstanceNode(); // 0x00403E40
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052E510
    virtual int OnCreate() override; // 0x00536700
    virtual int OnScheduledForDeletion() override; // 0x0052E0C0
    virtual void OnRender() override; // 0x0052E180
    virtual int OnPostLoadResolve() override; // 0x0052D830
    virtual int OnCreatedObjectFromFile() override; // 0x0052D680
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403DE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403DE0
    virtual SeManagerBase * GetManager() const override; // 0x00403DF0
    virtual int GetManagerListVisible() override; // 0x00403E10
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403E20
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403E30

    static SE_RTTI m_SE_RTTI;  // 0x00EA83B8
    static int ms_bEnableMotionBlur;  // 0x00B063C4
    static unsigned int ms_bEnableSSAO;  // 0x00B063C8

    // ~SeToneMappingRefInstanceNode();  // 0x00403F10
    static int GetEnableMotionBlur();  // 0x0052D620
    static void SetSSAOEnable(unsigned int);  // 0x0052D630 [file-fp]
    void OnDeleteToneMap(SlRenderContext&, void*);  // 0x0052D8E0
    void OnUpdateToneMapRefParams(SlRenderContext&, void*);  // 0x0052DAD0

    SeToneMappingRefParams m_params; // +0x80
    SlStringT<char> m_textureName; // +0x1A8
};

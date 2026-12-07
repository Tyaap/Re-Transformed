#pragma once
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class ShaderDefinitionBaseNode : public SeDefinitionNode
{
public:
    virtual ~ShaderDefinitionBaseNode(); // 0x00403350
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x004032D0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004032D0
    virtual SeManagerBase * GetManager() const override; // 0x004032E0
    virtual int GetManagerListVisible() override; // 0x00403300
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403310
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403320
    virtual void SetColourShader(SlRenderContext&); // 0x00403340
    virtual void UnSetColourShader(SlRenderContext&); // 0x00403340
    virtual void SetDepthShader(SlRenderContext&); // 0x00403340
    virtual void UnSetDepthShader(SlRenderContext&); // 0x00403340
    virtual int IsTranslucent(); // 0x0052CCC0

    static SE_RTTI m_SE_RTTI;  // 0x00EABF18

    // ~ShaderDefinitionBaseNode();  // 0x00403330
};

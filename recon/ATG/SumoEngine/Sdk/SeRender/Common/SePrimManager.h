#pragma once
#include "SlRender/Common/SlPrimitiveType.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionMaterialNode;
class SeMenu;
class SlPrimPacket_PosCol;
class SlPrimPacket_PosColTex;
class SlPrimitiveCreationParams;
class SlRenderContext;

class SePrimManager : public SeManagerBase
{
public:
    virtual ~SePrimManager() {} // 0x0053C170
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053C080
    virtual int OnCreateObjects() override; // 0x0053C0B0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0053C110
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0053C110
    virtual SeManagerBase *GetManager() const; // 0x0053C120
    virtual int GetManagerListVisible(); // 0x0053C140
    virtual unsigned int GetMetaFileSerialise() const; // 0x0053C150
    virtual void SetMetaFileSerialise(unsigned int); // 0x0053C160
    virtual int OnOpen() override; // 0x0052CCC0
    virtual void OnDeleteObjects() override; // 0x0053C100
    virtual void OnClose() override; // 0x0075B850

    int GetPosColBuffer(SeDefinitionMaterialNode *, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosCol &, unsigned int, void (*)(const SlPrimitiveCreationParams *, SlRenderContext &, bool), void *);  // 0x0053C1B0
    int GetPosColTexBuffer(SeDefinitionMaterialNode *, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosColTex &, unsigned int, void (*)(const SlPrimitiveCreationParams *, SlRenderContext &, bool), void *);  // 0x0053C200
    static SePrimManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A0
    static SE_RTTI m_SE_RTTI;  // 0x00EAB598

    SePrimManager();  // 0x0053C090
    // GetPosColBuffer(SeDefinitionMaterialNode*, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosCol&, unsigned int, void (const SlPrimitiveCreationParams*, SlRenderContext&, bool)*, void*);  // 0x0053C1B0
    // GetPosColTexBuffer(SeDefinitionMaterialNode*, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosColTex&, unsigned int, void (const SlPrimitiveCreationParams*, SlRenderContext&, bool)*, void*);  // 0x0053C200 [scored]
};

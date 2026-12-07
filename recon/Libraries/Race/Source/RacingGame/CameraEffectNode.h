#pragma once
#include "SlCore/Common/SlColourf.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlMaterialMemberRef.h"
#include "SeRender/Common/SeEntity.h"

class Racer;
class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

namespace AllStarFX {
class CameraEffectNode : public SeInstanceEntityNode
{
public:
    virtual ~CameraEffectNode(); // 0x00698CD0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00698B70
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00698B70
    virtual SeManagerBase * GetManager() const override; // 0x00698BB0
    virtual int GetManagerListVisible() override; // 0x00698B80
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00698B90
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00698BA0

    void Reset();  // 0x00698780
    static SE_RTTI m_SE_RTTI;  // 0x00EB3118

    void InitForViewport();  // 0x006980C0
    void StartEffect();  // 0x00698160
    void StopEffect(unsigned int);  // 0x006981C0 [scored]
    void UpdatePostIntegrate(float);  // 0x00698230
    // Reset();  // 0x00698780
    CameraEffectNode();  // 0x00698B00
    void FindMaterial(SlRenderContext&, void*);  // 0x00698D10
    void UpdateMaterial(SlRenderContext&, void*);  // 0x006990D0
    void Setup(Racer*);  // 0x00699270
    void UpdateEffect(float);  // 0x006995B0

    SePtr<SeNodeBase > m_effectRoot; // +0x180
    SePtr<SeGraphNode > m_model; // +0x188
    SlResPtr<SlMaterial2 > m_material; // +0x190
    SlMaterialMemberRef m_mulMember; // +0x194
    SlMaterialMemberRef m_addMember; // +0x19C
    int m_active; // +0x1A4
    Racer * m_pRacer; // +0x1A8
    SlColourf<0, 1, 2, 3> m_colourMul; // +0x1AC
    SlColourf<0, 1, 2, 3> m_colourAdd; // +0x1BC
    float m_blend; // +0x1CC
    float m_target; // +0x1D0
    float m_minSpeed; // +0x1D4
    float m_maxSpeed; // +0x1D8
    float m_strength; // +0x1DC
};
}

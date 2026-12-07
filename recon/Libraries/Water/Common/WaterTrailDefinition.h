#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeRender/Common/SeTexture.h"
#include "xmmintrin.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class WaterTrailDefinitionNode : public SeDefinitionNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB0D78
    // GetSE_RTTI() const;  // 0x004574F0
    // GetManager() const;  // 0x00457500
    // GetManagerListVisible();  // 0x00457520
    // GetMetaFileSerialise() const;  // 0x00457530
    // SetMetaFileSerialise(unsigned int);  // 0x00457540
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x00457550
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x00457740
    WaterTrailDefinitionNode();  // 0x004577E0
    ~WaterTrailDefinitionNode();  // 0x004578C0
    // ~WaterTrailDefinitionNode();  // 0x00457900
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004579A0
    int OnPostLoadResolve();  // 0x00457D60
    int OnScheduledForDeletion();  // 0x00457DE0

    __m128 m_unknown80; // +0x80
    __m128 m_uvScales; // +0x90
    __m128 m_uvVelocity; // +0xA0
    __m128 m_lifeSpan; // +0xB0
    SePtr<SeDefinitionTextureNode> m_normalTexture; // +0xC0
    SePtr<SeDefinitionTextureNode> m_diffuseTexture; // +0xC8
    float m_shadow; // +0xD0
    float m_lightScale; // +0xD4
    char m_unknownD8[0x8];
    unsigned int m_version; // +0xE0
    unsigned int m_normalTextureHash; // +0xE4
    unsigned int m_diffuseTextureHash; // +0xE8
    unsigned int m_debugFlags; // +0xEC
    SlStringT<char> m_unknownF0; // +0xF0
    SlStringT<char> m_unknown110; // +0x110
};
void __fastcall WaterTrailDefinition_InstanceMaterial(SlResPtr<SlMaterial2>& material, int, const WaterTrailDefinitionNode* definition, SlRenderContext& context);

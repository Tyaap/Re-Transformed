#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimation.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionAnimationStreamNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionAnimationStreamNode(); // 0x004F28C0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F1580
    virtual int OnScheduledForDeletion() override; // 0x004F23E0
    virtual int OnCreatedObjectFromFile() override; // 0x004F1710
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F2380
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F2380
    virtual SeManagerBase *GetManager() const; // 0x004F2390
    virtual int GetManagerListVisible(); // 0x004F23B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F23C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F23D0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x004F2470

    static SE_RTTI m_SE_RTTI;  // 0x00EA9458

    SeDefinitionAnimationStreamNode();  // 0x004F2360

    SlResPtr<SlAnimation> m_animation; // +0x80
    char m_unknown84[0x4];
    unsigned int m_playLooped; // +0x88
    int m_autoPlay; // +0x8C
};

#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeInstanceAnimationStreamNode : public SeInstanceNode
{
public:
    // m_playing values; type from the Wii U (Play takes it), enumerator names from the Playing attribute enum
    // strings, prefix guessed
    enum PlayType
    {
        PlayType_NotPlaying, PlayType_Forward, PlayType_Reverse
    };
    // m_blendTranslateMode / m_blendRotateMode / m_blendScaleMode values; enumerator names from the
    // BlendTranslateMode / BlendRotateMode / BlendScaleMode attribute enum strings, Guessed: the type name
    enum BlendMode
    {
        BlendMode_Normal, BlendMode_Additive, BlendMode_Subtractive
    };
    virtual ~SeInstanceAnimationStreamNode() {} // 0x004F1EE0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F1840
    virtual void OnDelete() override; // 0x0044C020
    virtual void OnUpdate() override; // 0x004F2590
    virtual int OnReset() override; // 0x004F1F20
    virtual void OnTrigger() override; // 0x004F2800
    virtual void OnStopTrigger() override; // 0x004F2880
    virtual int OnPostLoadResolve(); // 0x004F2550
    virtual int OnCreatedObjectFromFile() override; // 0x004F1510
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F1E80
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F1E80
    virtual SeManagerBase *GetManager() const; // 0x004F1E90
    virtual int GetManagerListVisible(); // 0x004F1EB0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F1EC0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F1ED0
    virtual void OnRemovedFromGraph(); // 0x004F22B0
    virtual void OnAddedToGraph() override; // 0x004F22F0

    float GetLength() const { if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0) { return 0.0f; } const SeDefinitionNode* const definition = m_pDefinition; if (definition == 0) { return 0.0f; } const SlAnimation* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(definition)->m_animation.Get(); const SlAnimDataSumo* const header = animation != 0 ? animation->m_pHeader : 0; return header != 0 ? header->m_length : 0.0f; }  // 0x00574C00 out of line where not inlined
    static SE_RTTI m_SE_RTTI;  // 0x00EBD9E8

    SeInstanceAnimationStreamNode();  // 0x004F1E10
    void Pause();  // 0x004F1E70
    void Stop();  // 0x004F1F50 [callgraph3]
    int Initialise();  // 0x004F2170 [file-fp]
    void Play(SeInstanceAnimationStreamNode::PlayType);  // 0x004F27B0
    // GetLength() const;  // 0x00574C00
    float GetFraction() const;  // 0x00741AD0

    int m_playing; // +0x80
    unsigned int m_playLooped; // +0x84
    int m_autoPlay; // +0x88
    int m_reachedEnd; // +0x8C
    unsigned int m_loopCount; // +0x90
    float m_weight; // +0x94
    unsigned int m_blendTranslateMode; // +0x98
    unsigned int m_blendRotateMode; // +0x9C
    unsigned int m_blendScaleMode; // +0xA0
    float m_duration; // +0xA4
    char m_unknownA8[0x8]; // up to the class size 0xB0
};

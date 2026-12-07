#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseEnvironmentTypes.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

float SlAbs(float value);  // 0x004F8D70

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeAudio_Wwise_Environment_DefinitionNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA3C70
    int OnCreatedObjectFromFile();  // 0x004F63B0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F6BE0
    int OnCreate();  // 0x004F8D20
    // GetSE_RTTI() const;  // 0x004F8E10
    // GetManager() const;  // 0x004F8E20
    // GetManagerListVisible();  // 0x004F8E40
    // GetMetaFileSerialise() const;  // 0x004F8E50
    // SetMetaFileSerialise(unsigned int);  // 0x004F8E60
    SeAudio_Wwise_Environment_DefinitionNode();  // 0x004F94A0
    ~SeAudio_Wwise_Environment_DefinitionNode();  // 0x004F9530
    void SetVolumeRTCPFromEnvironmentName();  // 0x004F95C0
    int OnPostLoadResolve();  // 0x004F9D90
    SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int);  // 0x004F9E20
    void OnTrigger();  // 0x004F9F50

    unsigned int m_environmentId; // +0xD0
    SlStringT<char> m_envName; // +0xD4
    unsigned int m_volumeRtpc; // +0xF4
    unsigned int m_unknownF8; // +0xF8
    unsigned int m_unknownFC; // +0xFC
};

class SeManagerBase;

class SeAudio_Wwise_Environment_InstanceNode : public SeInstanceTransformNode
{
public:
    // m_shape values; enumerator names from the shape attribute enum strings, type name guessed
    enum EShape
    {
        Shape_Sphere, Shape_Box
    };
    virtual ~SeAudio_Wwise_Environment_InstanceNode() {} // 0x004F8F20
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F76E0
    virtual int OnCreate() override; // 0x004F9DA0
    virtual int OnScheduledForDeletion() override; // 0x004FA8E0
    virtual void OnDelete() override; // 0x0044C020
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x004F9480
    virtual void OnUpdate() override; // 0x004FAA80
    virtual void OnTrigger() override; // 0x004F9140
    virtual int OnPostLoadResolve() override; // 0x004F96A0
    virtual int OnCreatedObjectFromFile() override; // 0x004F6DD0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F8D90
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F8D90
    virtual SeManagerBase *GetManager() const; // 0x004F8DA0
    virtual int GetManagerListVisible(); // 0x004F8DC0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F8DD0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004F8DE0

    static SE_RTTI m_SE_RTTI;  // 0x00EA9DD8

    SeAudio_Wwise_Environment_InstanceNode();  // 0x004F8E70
    float GetScaledRadius();  // 0x004F8F60
    float GetScaledHeight();  // 0x004F9000
    float GetScaledLength();  // 0x004F90A0
    float GetEffectValue(const SlSimdMath::SlMatrix4&);  // 0x004F9710
    void RemovePatron(SeInstanceTransformNode*);  // 0x004FA020
    void UpdateListeners();  // 0x004FA080
    void AddPatron(SeInstanceTransformNode*);  // 0x004FA390
    void UpdatePatrons();  // 0x004FA990
    void StopProcessing();  // 0x004FAA30

    int m_shape; // +0x160
    float m_fade; // +0x164
    float m_value; // +0x168
    float m_radius; // +0x16C
    float m_width; // +0x170
    float m_height; // +0x174
    float m_length; // +0x178
    int m_stopped; // +0x17C
    SeWeakPtr<SeAudio_WwiseEnvironmentPatrons > m_pPatrons; // +0x180
    SlSimdMath::SlMatrix4 m_inverseMatrix; // +0x190
};

class SeInstanceTransformNode;

class SeAudio_Wwise_Environment_Object
{
public:
    void SetObject(SeInstanceTransformNode*);  // 0x004F8D40
    void Reset();  // 0x004F9E10
    SeAudio_Wwise_Environment_Object();  // 0x004FA240
    ~SeAudio_Wwise_Environment_Object();  // 0x004FA2B0 [file-fp]
    void SetEnvironmentValue(unsigned int, float);  // 0x004FA4B0
    void SendValuesToWise();  // 0x004FA680

    SeAudio_WwiseEnvironmentValues m_values; // +0x0
    SeAudio_WwiseEnvironmentValues m_sent; // +0x20
    unsigned int m_objectId; // +0x40
    SeInstanceTransformNode * m_pNode; // +0x44
};

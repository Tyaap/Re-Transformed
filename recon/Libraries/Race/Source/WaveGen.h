#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Water/Common/Water13SplashDefinition.h"

namespace SlSimdMath { class SlVector4; }

void SlVector4_Fast_SetSinCos4(SlSimdMath::SlVector4& sinOut, SlSimdMath::SlVector4& cosOut, const SlSimdMath::SlVector4& angles);  // 0x0046BBB0

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class TidalWaveGenDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~TidalWaveGenDefinitionNode(); // 0x006963C0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00696380
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00696380
    virtual SeManagerBase * GetManager() const override; // 0x00696580
    virtual int GetManagerListVisible() override; // 0x00696390
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006963A0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006963B0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00697790

    static SE_RTTI m_SE_RTTI;  // 0x00EB6EF0

    TidalWaveGenDefinitionNode();  // 0x00696360
};

class SeManagerBase;

class TidalWaveGenInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~TidalWaveGenInstanceNode(); // 0x00696500
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00696B20
    virtual int OnCreate() override; // 0x00697580
    virtual void OnUpdate() override; // 0x006975F0
    virtual int OnReset() override; // 0x006965D0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006964C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006964C0
    virtual SeManagerBase * GetManager() const override; // 0x006965A0
    virtual int GetManagerListVisible() override; // 0x006964D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006964E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006964F0

    static SE_RTTI m_SE_RTTI;  // 0x00EBD788

    TidalWaveGenInstanceNode();  // 0x00696400

    Water13TidalWave::Definition m_definition; // +0x160
    float m_frequency; // +0x188
    float m_clock; // +0x18C
};

class WaveGenDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~WaveGenDefinitionNode(); // 0x00696210
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006961D0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006961D0
    virtual SeManagerBase * GetManager() const override; // 0x00696540
    virtual int GetManagerListVisible() override; // 0x006961E0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006961F0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00696200
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006976B0

    static SE_RTTI m_SE_RTTI;  // 0x00EA0E28

    WaveGenDefinitionNode();  // 0x006961B0
};

class WaveGenInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~WaveGenInstanceNode(); // 0x00696320
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x006965E0
    virtual int OnCreate() override; // 0x00697580
    virtual void OnUpdate() override; // 0x006974C0
    virtual int OnReset() override; // 0x006965C0
    virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006962E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006962E0
    virtual SeManagerBase * GetManager() const override; // 0x00696560
    virtual int GetManagerListVisible() override; // 0x006962F0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00696300
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00696310

    static SE_RTTI m_SE_RTTI;  // 0x00EAA758

    WaveGenInstanceNode();  // 0x00696250

    Water13CircularSplash::Definition m_definition; // +0x160
    float m_frequency; // +0x17C
    float m_clock; // +0x180
};

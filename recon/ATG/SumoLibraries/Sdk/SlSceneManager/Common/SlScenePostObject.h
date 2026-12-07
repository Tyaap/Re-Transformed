#pragma once
#include "SlResPtr.h"
#include "SlSceneRtti.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;

class SlScenePostObject : public SlSceneRtti
{
public:
    virtual ~SlScenePostObject(); // 0x004DC710
    virtual int Id() const override; // 0x004DC600
    virtual int Is(unsigned int) override; // 0x004DC630
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00929140

    SlScenePostObject() : m_pass(0), m_passArg(0), m_enabled(1) {}
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    SlResPtr<SlMaterial2> m_material; // +0x8
    unsigned int m_pass; // +0xC
    unsigned int m_passArg; // +0x10
    unsigned int m_enabled; // +0x14
};

SlSceneRef<SlScenePostObject> SlScenePostObject_Create();  // 0x004DC6A0
